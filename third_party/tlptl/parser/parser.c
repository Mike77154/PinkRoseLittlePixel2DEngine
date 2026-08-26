#include "parser.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int gk_parser_is_value_token(GK_TokenKind kind)
{
    return kind == GK_TOKEN_IDENT || kind == GK_TOKEN_STRING || kind == GK_TOKEN_NUMBER;
}

static int gk_parser_is_comparison_token(GK_TokenKind kind)
{
    return kind == GK_TOKEN_EQEQ || kind == GK_TOKEN_NEQ || kind == GK_TOKEN_LT || kind == GK_TOKEN_LTE || kind == GK_TOKEN_GT || kind == GK_TOKEN_GTE;
}

static char *gk_parser_token_text(GK_Parser *parser, const GK_Token *token)
{
    if (token->kind == GK_TOKEN_STRING)
    {
        if (token->length >= 2)
        {
            return gk_arena_strndup(parser->arena, token->text + 1, (size_t)(token->length - 2));
        }
        return gk_arena_strdup(parser->arena, "");
    }
    return gk_arena_strndup(parser->arena, token->text, (size_t)token->length);
}

static char *gk_parser_join_tokens(GK_Parser *parser, const GK_Token *tokens, int count)
{
    size_t total;
    int i;
    char *out;
    char *cursor;
    total = 1;
    for (i = 0; i < count; ++i)
    {
        total += (size_t)tokens[i].length;
        if (i + 1 < count)
        {
            total += 1;
        }
    }
    out = (char *)gk_arena_alloc(parser->arena, total, 1);
    if (!out)
    {
        return 0;
    }
    cursor = out;
    for (i = 0; i < count; ++i)
    {
        memcpy(cursor, tokens[i].text, (size_t)tokens[i].length);
        cursor += tokens[i].length;
        if (i + 1 < count)
        {
            *cursor++ = ' ';
        }
    }
    *cursor = '\0';
    return out;
}

static int gk_parser_make_value(GK_Parser *parser, const GK_Token *token, GK_Value *out_value, GK_Error *error)
{
    char *text;
    char *endptr;
    (void)error;
    memset(out_value, 0, sizeof(*out_value));
    if (token->kind == GK_TOKEN_STRING)
    {
        text = gk_parser_token_text(parser, token);
        out_value->kind = GK_VALUE_STRING;
        out_value->str_value = text;
        return text ? GK_OK : GK_ERROR;
    }
    if (token->kind == GK_TOKEN_NUMBER)
    {
        text = gk_parser_token_text(parser, token);
        if (!text)
        {
            return GK_ERROR;
        }
        out_value->kind = GK_VALUE_INT;
        out_value->int_value = strtol(text, &endptr, 10);
        (void)endptr;
        return GK_OK;
    }
    if (token->kind == GK_TOKEN_IDENT)
    {
        text = gk_parser_token_text(parser, token);
        if (!text)
        {
            return GK_ERROR;
        }
        if (gk_is_true_name(text))
        {
            out_value->kind = GK_VALUE_BOOL;
            out_value->int_value = 1;
            return GK_OK;
        }
        if (gk_is_false_name(text))
        {
            out_value->kind = GK_VALUE_BOOL;
            out_value->int_value = 0;
            return GK_OK;
        }
        out_value->kind = GK_VALUE_IDENT;
        out_value->str_value = text;
        return GK_OK;
    }
    return GK_ERROR;
}

static int gk_parser_ensure_object(GK_Parser *parser, const GK_Token *token, GK_Error *error)
{
    if (parser->current_object < 0)
    {
        gk_error_set(error, token->line, token->column, "expected object header before %s%s", "statement", "");
        return GK_ERROR;
    }
    return GK_OK;
}

static int gk_parser_ensure_event(GK_Parser *parser, const GK_Token *token, GK_Error *error)
{
    if (parser->current_event < 0)
    {
        gk_error_set(error, token->line, token->column, "expected event block before %s%s", "action", "");
        return GK_ERROR;
    }
    return GK_OK;
}

static int gk_parser_ensure_rule(GK_Parser *parser, const GK_Token *token, GK_Error *error)
{
    int rc;
    if (parser->current_rule >= 0)
    {
        return GK_OK;
    }
    rc = gk_parser_ensure_event(parser, token, error);
    if (rc != GK_OK)
    {
        return rc;
    }
    parser->current_rule = gk_ast_add_rule(parser->ast, parser->current_object, parser->current_event, GK_COND_NONE, 0, 0, 0, 0, error);
    return parser->current_rule >= 0 ? GK_OK : GK_ERROR;
}

static int gk_parser_parse_header(GK_Parser *parser, const GK_Token *line_tokens, int count, GK_Error *error)
{
    char *kind;
    char *name;
    if (count < 4 || line_tokens[0].kind != GK_TOKEN_LBRACKET || line_tokens[count - 1].kind != GK_TOKEN_RBRACKET)
    {
        gk_error_set(error, line_tokens[0].line, line_tokens[0].column, "invalid header %s%s", "", "");
        return GK_ERROR;
    }
    kind = gk_parser_token_text(parser, &line_tokens[1]);
    if (count == 4)
    {
        name = gk_parser_token_text(parser, &line_tokens[2]);
    }
    else
    {
        name = gk_parser_join_tokens(parser, &line_tokens[2], count - 3);
    }
    if (!kind || !name)
    {
        gk_error_set(error, line_tokens[0].line, line_tokens[0].column, "arena exhausted for header %s%s", "", "");
        return GK_ERROR;
    }
    parser->current_object = gk_ast_add_object(parser->ast, kind, name, error);
    if (parser->current_object < 0)
    {
        return GK_ERROR;
    }
    parser->current_event = -1;
    parser->current_rule = -1;
    return GK_OK;
}

static int gk_parser_parse_assignment(GK_Parser *parser, const GK_Token *line_tokens, int count, GK_Error *error)
{
    GK_Value value;
    char *key;
    int rc;
    rc = gk_parser_ensure_object(parser, &line_tokens[0], error);
    if (rc != GK_OK)
    {
        return rc;
    }
    if (count != 3 || line_tokens[1].kind != GK_TOKEN_EQUALS)
    {
        gk_error_set(error, line_tokens[0].line, line_tokens[0].column, "invalid assignment %s%s", "", "");
        return GK_ERROR;
    }
    key = gk_parser_token_text(parser, &line_tokens[0]);
    if (!key)
    {
        return GK_ERROR;
    }
    rc = gk_parser_make_value(parser, &line_tokens[2], &value, error);
    if (rc != GK_OK)
    {
        gk_error_set(error, line_tokens[2].line, line_tokens[2].column, "invalid assignment value %s%s", "", "");
        return rc;
    }
    return gk_ast_add_property(parser->ast, parser->current_object, key, &value, error) >= 0 ? GK_OK : GK_ERROR;
}

static int gk_parser_parse_arg_list(GK_Parser *parser, const GK_Token *tokens, int count, GK_Value *args, int *out_argc, GK_Error *error)
{
    int i;
    int argc;
    GK_Value value;
    argc = 0;
    for (i = 0; i < count; ++i)
    {
        if (tokens[i].kind == GK_TOKEN_COMMA)
        {
            continue;
        }
        if (!gk_parser_is_value_token(tokens[i].kind))
        {
            gk_error_set(error, tokens[i].line, tokens[i].column, "expected argument near %s%s", "", "");
            return GK_ERROR;
        }
        if (argc >= GK_MAX_ARGS)
        {
            gk_error_set(error, tokens[i].line, tokens[i].column, "too many arguments %s%s", "", "");
            return GK_ERROR;
        }
        if (gk_parser_make_value(parser, &tokens[i], &value, error) != GK_OK)
        {
            return GK_ERROR;
        }
        args[argc++] = value;
    }
    *out_argc = argc;
    return GK_OK;
}

static const char *gk_parser_keyword_operator_name(const char *text)
{
    if (gk_streq(text, "contains"))
    {
        return "contains";
    }
    if (gk_streq(text, "starts_with"))
    {
        return "starts_with";
    }
    if (gk_streq(text, "ends_with"))
    {
        return "ends_with";
    }
    return 0;
}

static const char *gk_parser_token_operator_name(GK_TokenKind kind)
{
    switch (kind)
    {
        case GK_TOKEN_EQEQ: return "eq";
        case GK_TOKEN_NEQ: return "neq";
        case GK_TOKEN_LT: return "lt";
        case GK_TOKEN_LTE: return "lte";
        case GK_TOKEN_GT: return "gt";
        case GK_TOKEN_GTE: return "gte";
        default: return 0;
    }
}

static int gk_parser_parse_condition_infix(GK_Parser *parser, const GK_Token *line_tokens, int idx, int count, int *negate, char **predicate_name, GK_Value *args, int *argc, GK_Error *error)
{
    const char *op_name;
    int rc;

    if (idx + 2 >= count - 1)
    {
        return GK_FALSE;
    }
    if (!gk_parser_is_value_token(line_tokens[idx].kind) || !gk_parser_is_value_token(line_tokens[idx + 2].kind))
    {
        return GK_FALSE;
    }

    op_name = 0;
    if (gk_parser_is_comparison_token(line_tokens[idx + 1].kind))
    {
        op_name = gk_parser_token_operator_name(line_tokens[idx + 1].kind);
    }
    else if (line_tokens[idx + 1].kind == GK_TOKEN_IDENT)
    {
        char *op_text;
        op_text = gk_parser_token_text(parser, &line_tokens[idx + 1]);
        if (!op_text)
        {
            return GK_ERROR;
        }
        if (gk_streq(op_text, "is") && idx + 3 < count - 1 && line_tokens[idx + 2].kind == GK_TOKEN_IDENT)
        {
            char *not_text;
            not_text = gk_parser_token_text(parser, &line_tokens[idx + 2]);
            if (not_text && gk_streq(not_text, "not") && gk_parser_is_value_token(line_tokens[idx + 3].kind) && idx + 4 == count - 1)
            {
                op_name = "eq";
                *negate = !*negate;
                rc = gk_parser_make_value(parser, &line_tokens[idx], &args[0], error);
                if (rc != GK_OK)
                {
                    return GK_ERROR;
                }
                rc = gk_parser_make_value(parser, &line_tokens[idx + 3], &args[1], error);
                if (rc != GK_OK)
                {
                    return GK_ERROR;
                }
                *predicate_name = gk_arena_strdup(parser->arena, op_name);
                *argc = 2;
                return GK_TRUE;
            }
        }
        if (gk_streq(op_text, "is"))
        {
            op_name = "eq";
        }
        if (!op_name)
        {
            op_name = gk_parser_keyword_operator_name(op_text);
        }
    }

    if (!op_name)
    {
        return GK_FALSE;
    }
    if (idx + 3 != count - 1)
    {
        gk_error_set(error, line_tokens[idx].line, line_tokens[idx].column, "invalid infix condition %s%s", "", "");
        return GK_ERROR;
    }
    rc = gk_parser_make_value(parser, &line_tokens[idx], &args[0], error);
    if (rc != GK_OK)
    {
        return GK_ERROR;
    }
    rc = gk_parser_make_value(parser, &line_tokens[idx + 2], &args[1], error);
    if (rc != GK_OK)
    {
        return GK_ERROR;
    }
    *predicate_name = gk_arena_strdup(parser->arena, op_name);
    *argc = 2;
    return GK_TRUE;
}

static int gk_parser_parse_condition(GK_Parser *parser, const GK_Token *line_tokens, int count, GK_Error *error)
{
    GK_CondKind cond_kind;
    int idx;
    int negate;
    char *predicate_name;
    GK_Value args[GK_MAX_ARGS];
    int argc;
    int rc;
    int parsed;
    char *head;

    cond_kind = GK_COND_NONE;
    predicate_name = 0;
    argc = 0;
    idx = 1;
    negate = 0;
    memset(args, 0, sizeof(args));

    head = gk_parser_token_text(parser, &line_tokens[0]);
    if (head && gk_streq(head, "if"))
    {
        cond_kind = GK_COND_IF;
    }
    else if (head && gk_streq(head, "when"))
    {
        cond_kind = GK_COND_WHEN;
    }
    else
    {
        cond_kind = GK_COND_UNLESS;
        negate = 1;
    }

    rc = gk_parser_ensure_event(parser, &line_tokens[0], error);
    if (rc != GK_OK)
    {
        return rc;
    }

    if (idx < count - 1 && line_tokens[idx].kind == GK_TOKEN_IDENT)
    {
        char *kw;
        kw = gk_parser_token_text(parser, &line_tokens[idx]);
        if (kw && gk_streq(kw, "not"))
        {
            negate = !negate;
            idx += 1;
        }
    }

    parsed = gk_parser_parse_condition_infix(parser, line_tokens, idx, count, &negate, &predicate_name, args, &argc, error);
    if (parsed == GK_ERROR)
    {
        return GK_ERROR;
    }
    if (parsed == GK_FALSE)
    {
        if (idx < count - 1 && line_tokens[idx].kind == GK_TOKEN_IDENT)
        {
            predicate_name = gk_parser_token_text(parser, &line_tokens[idx]);
            idx += 1;
            if (idx < count - 1 && line_tokens[idx].kind == GK_TOKEN_LPAREN)
            {
                int start;
                int end;
                start = idx + 1;
                end = count - 2;
                if (line_tokens[count - 2].kind != GK_TOKEN_RPAREN)
                {
                    gk_error_set(error, line_tokens[0].line, line_tokens[0].column, "invalid condition %s%s", "", "");
                    return GK_ERROR;
                }
                rc = gk_parser_parse_arg_list(parser, &line_tokens[start], end - start, args, &argc, error);
                if (rc != GK_OK)
                {
                    return rc;
                }
            }
            else
            {
                args[0].kind = GK_VALUE_IDENT;
                args[0].str_value = predicate_name;
                predicate_name = gk_arena_strdup(parser->arena, "truthy");
                argc = 1;
            }
        }
        else
        {
            gk_error_set(error, line_tokens[0].line, line_tokens[0].column, "invalid condition head %s%s", "", "");
            return GK_ERROR;
        }
    }

    parser->current_rule = gk_ast_add_rule(parser->ast, parser->current_object, parser->current_event, cond_kind, negate, predicate_name, args, argc, error);
    return parser->current_rule >= 0 ? GK_OK : GK_ERROR;
}

static int gk_parser_parse_always_block(GK_Parser *parser, const GK_Token *line_tokens, GK_Error *error)
{
    int rc;
    rc = gk_parser_ensure_event(parser, &line_tokens[0], error);
    if (rc != GK_OK)
    {
        return rc;
    }
    parser->current_rule = gk_ast_add_rule(parser->ast, parser->current_object, parser->current_event, GK_COND_NONE, 0, 0, 0, 0, error);
    return parser->current_rule >= 0 ? GK_OK : GK_ERROR;
}

static int gk_parser_parse_block(GK_Parser *parser, const GK_Token *line_tokens, int count, GK_Error *error)
{
    char *name;
    char *head;
    if (count < 2 || line_tokens[count - 1].kind != GK_TOKEN_COLON)
    {
        gk_error_set(error, line_tokens[0].line, line_tokens[0].column, "invalid block %s%s", "", "");
        return GK_ERROR;
    }
    head = gk_parser_token_text(parser, &line_tokens[0]);
    if (head && (gk_streq(head, "if") || gk_streq(head, "when") || gk_streq(head, "unless")))
    {
        return gk_parser_parse_condition(parser, line_tokens, count, error);
    }
    if (head && (gk_streq(head, "always") || gk_streq(head, "default") || gk_streq(head, "otherwise")))
    {
        return gk_parser_parse_always_block(parser, line_tokens, error);
    }
    if (gk_parser_ensure_object(parser, &line_tokens[0], error) != GK_OK)
    {
        return GK_ERROR;
    }
    name = gk_parser_join_tokens(parser, line_tokens, count - 1);
    if (!name)
    {
        gk_error_set(error, line_tokens[0].line, line_tokens[0].column, "arena exhausted for block %s%s", "", "");
        return GK_ERROR;
    }
    parser->current_event = gk_ast_add_event(parser->ast, parser->current_object, name, error);
    if (parser->current_event < 0)
    {
        return GK_ERROR;
    }
    parser->current_rule = -1;
    return GK_OK;
}

static int gk_parser_parse_action(GK_Parser *parser, const GK_Token *line_tokens, int count, GK_ActionKind kind, GK_Error *error)
{
    char *name;
    GK_Value args[GK_MAX_ARGS];
    int argc;
    int rc;
    rc = gk_parser_ensure_rule(parser, &line_tokens[0], error);
    if (rc != GK_OK)
    {
        return rc;
    }
    if (count < 2 || line_tokens[1].kind != GK_TOKEN_IDENT)
    {
        gk_error_set(error, line_tokens[0].line, line_tokens[0].column, "invalid action %s%s", "", "");
        return GK_ERROR;
    }
    name = gk_parser_token_text(parser, &line_tokens[1]);
    if (!name)
    {
        return GK_ERROR;
    }
    argc = 0;
    memset(args, 0, sizeof(args));
    if (count > 2)
    {
        rc = gk_parser_parse_arg_list(parser, &line_tokens[2], count - 2, args, &argc, error);
        if (rc != GK_OK)
        {
            return rc;
        }
    }
    return gk_ast_add_action(parser->ast, parser->current_object, parser->current_event, parser->current_rule, kind, name, args, argc, error) >= 0 ? GK_OK : GK_ERROR;
}

static int gk_parser_parse_call(GK_Parser *parser, const GK_Token *line_tokens, int count, GK_Error *error)
{
    char *name;
    GK_Value args[GK_MAX_ARGS];
    int argc;
    int rc;
    rc = gk_parser_ensure_rule(parser, &line_tokens[0], error);
    if (rc != GK_OK)
    {
        return rc;
    }
    if (count < 3 || line_tokens[0].kind != GK_TOKEN_LPAREN || line_tokens[count - 1].kind != GK_TOKEN_RPAREN || line_tokens[1].kind != GK_TOKEN_IDENT)
    {
        gk_error_set(error, line_tokens[0].line, line_tokens[0].column, "invalid call expression %s%s", "", "");
        return GK_ERROR;
    }
    name = gk_parser_token_text(parser, &line_tokens[1]);
    if (!name)
    {
        return GK_ERROR;
    }
    argc = 0;
    memset(args, 0, sizeof(args));
    if (count > 3)
    {
        rc = gk_parser_parse_arg_list(parser, &line_tokens[2], count - 3, args, &argc, error);
        if (rc != GK_OK)
        {
            return rc;
        }
    }
    return gk_ast_add_action(parser->ast, parser->current_object, parser->current_event, parser->current_rule, GK_ACTION_CALL, name, args, argc, error) >= 0 ? GK_OK : GK_ERROR;
}

static int gk_parser_parse_line(GK_Parser *parser, const GK_Token *line_tokens, int count, GK_Error *error)
{
    int i;
    if (count <= 0)
    {
        return GK_OK;
    }
    if (line_tokens[0].kind == GK_TOKEN_COMMENT)
    {
        return GK_OK;
    }
    if (line_tokens[0].kind == GK_TOKEN_LBRACKET)
    {
        return gk_parser_parse_header(parser, line_tokens, count, error);
    }
    for (i = 0; i < count; ++i)
    {
        if (line_tokens[i].kind == GK_TOKEN_EQUALS)
        {
            return gk_parser_parse_assignment(parser, line_tokens, count, error);
        }
    }
    if (line_tokens[count - 1].kind == GK_TOKEN_COLON)
    {
        return gk_parser_parse_block(parser, line_tokens, count, error);
    }
    if (line_tokens[0].kind == GK_TOKEN_BANG)
    {
        return gk_parser_parse_action(parser, line_tokens, count, GK_ACTION_SELF, error);
    }
    if (line_tokens[0].kind == GK_TOKEN_AT)
    {
        return gk_parser_parse_action(parser, line_tokens, count, GK_ACTION_SYSTEM, error);
    }
    if (line_tokens[0].kind == GK_TOKEN_LPAREN)
    {
        return gk_parser_parse_call(parser, line_tokens, count, error);
    }
    gk_error_set(error, line_tokens[0].line, line_tokens[0].column, "unrecognized line %s%s", "", "");
    return GK_ERROR;
}

void gk_parser_init(GK_Parser *parser, const GK_TokenBuffer *tokens, GK_Ast *ast, GK_Arena *arena)
{
    parser->tokens = tokens;
    parser->position = 0;
    parser->ast = ast;
    parser->arena = arena;
    parser->current_object = -1;
    parser->current_event = -1;
    parser->current_rule = -1;
}

int gk_parser_parse(GK_Parser *parser, GK_Error *error)
{
    GK_Token line_tokens[256];
    int line_count;
    const GK_Token *token;
    int rc;

    line_count = 0;
    while (parser->position < parser->tokens->count)
    {
        token = &parser->tokens->tokens[parser->position++];
        if (token->kind == GK_TOKEN_EOF)
        {
            rc = gk_parser_parse_line(parser, line_tokens, line_count, error);
            if (rc != GK_OK)
            {
                return rc;
            }
            return GK_OK;
        }
        if (token->kind == GK_TOKEN_NEWLINE)
        {
            rc = gk_parser_parse_line(parser, line_tokens, line_count, error);
            if (rc != GK_OK)
            {
                return rc;
            }
            line_count = 0;
            continue;
        }
        if (token->kind == GK_TOKEN_COMMENT)
        {
            continue;
        }
        if (line_count >= 256)
        {
            gk_error_set(error, token->line, token->column, "line too long %s%s", "", "");
            return GK_ERROR;
        }
        line_tokens[line_count++] = *token;
    }
    return GK_OK;
}
