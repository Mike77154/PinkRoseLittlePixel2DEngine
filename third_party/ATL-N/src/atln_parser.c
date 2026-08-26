#include "atln/atln_parser.h"

static ATLN_Bool atln_is_separator_token(ATLN_TokenKind kind)
{
    return (ATLN_Bool) (kind == ATLN_TK_NEWLINE || kind == ATLN_TK_SEMICOLON);
}

static ATLN_Bool atln_is_eol_token(ATLN_TokenKind kind)
{
    return (ATLN_Bool) (kind == ATLN_TK_NEWLINE || kind == ATLN_TK_SEMICOLON || kind == ATLN_TK_DEDENT || kind == ATLN_TK_RBRACE || kind == ATLN_TK_EOF);
}

static ATLN_Bool atln_is_name_token(ATLN_TokenKind kind)
{
    if (kind == ATLN_TK_IDENTIFIER) {
        return ATLN_TRUE;
    }
    if (kind >= ATLN_TK_KW_TRANSFORM && kind <= ATLN_TK_KW_CIRCLES) {
        return ATLN_TRUE;
    }
    return ATLN_FALSE;
}

static ATLN_Bool atln_is_top_unit_token(ATLN_TokenKind kind)
{
    return (ATLN_Bool) (kind == ATLN_TK_KW_TRANSFORM || kind == ATLN_TK_KW_IMAGE || kind == ATLN_TK_KW_SHOW || kind == ATLN_TK_KW_SCENE);
}

static ATLN_Bool atln_is_expr_stop_token(ATLN_TokenKind kind)
{
    if (kind == ATLN_TK_NEWLINE || kind == ATLN_TK_SEMICOLON || kind == ATLN_TK_DEDENT || kind == ATLN_TK_RBRACE || kind == ATLN_TK_COLON || kind == ATLN_TK_COMMA || kind == ATLN_TK_EOF || kind == ATLN_TK_KW_WITH) {
        return ATLN_TRUE;
    }
    return ATLN_FALSE;
}

static ATLN_Bool atln_is_expr_join_token(ATLN_TokenKind kind)
{
    if (kind == ATLN_TK_PLUS || kind == ATLN_TK_MINUS || kind == ATLN_TK_STAR || kind == ATLN_TK_SLASH || kind == ATLN_TK_DOT || kind == ATLN_TK_LPAREN || kind == ATLN_TK_LBRACKET) {
        return ATLN_TRUE;
    }
    return ATLN_FALSE;
}

static void atln_parser_advance(ATLN_Parser *parser)
{
    parser->current = atln_lexer_next(&parser->lexer);
    if (parser->current.kind == ATLN_TK_ERROR && parser->diag != 0) {
        atln_diag_set(parser->diag, ATLN_ERR_LEX, parser->current.line, parser->current.column, parser->lexer.diag.message);
    }
}

static ATLN_Result atln_parser_error(ATLN_Parser *parser, const char *message)
{
    atln_diag_set(parser->diag, ATLN_ERR_PARSE, parser->current.line, parser->current.column, message);
    return ATLN_ERR_PARSE;
}

static ATLN_Result atln_expect(ATLN_Parser *parser, ATLN_TokenKind kind, const char *message)
{
    if (parser->current.kind != kind) {
        return atln_parser_error(parser, message);
    }
    atln_parser_advance(parser);
    return ATLN_OK;
}

static void atln_skip_newlines(ATLN_Parser *parser)
{
    while (parser->current.kind == ATLN_TK_NEWLINE || parser->current.kind == ATLN_TK_SEMICOLON || parser->current.kind == ATLN_TK_INDENT || parser->current.kind == ATLN_TK_DEDENT) {
        atln_parser_advance(parser);
    }
}

static void atln_skip_suite_separators(ATLN_Parser *parser, ATLN_Bool skip_indent_tokens)
{
    while (parser->current.kind == ATLN_TK_NEWLINE || parser->current.kind == ATLN_TK_SEMICOLON || (skip_indent_tokens && (parser->current.kind == ATLN_TK_INDENT || parser->current.kind == ATLN_TK_DEDENT))) {
        atln_parser_advance(parser);
    }
}

static ATLN_Result atln_parse_name_symbol(ATLN_Parser *parser, int *out_symbol, ATLN_Span *out_span)
{
    const char *start;
    const char *end;
    ATLN_Token prev;
    ATLN_Span span;
    int symbol;
    if (parser == 0 || out_symbol == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (atln_is_name_token(parser->current.kind) == ATLN_FALSE) {
        return atln_parser_error(parser, "expected name");
    }
    start = parser->current.lexeme.ptr;
    prev = parser->current;
    atln_parser_advance(parser);
    while (parser->current.kind == ATLN_TK_DOT) {
        prev = parser->current;
        atln_parser_advance(parser);
        if (atln_is_name_token(parser->current.kind) == ATLN_FALSE) {
            return atln_parser_error(parser, "expected name after dot");
        }
        prev = parser->current;
        atln_parser_advance(parser);
    }
    end = prev.lexeme.ptr + prev.lexeme.len;
    span.ptr = start;
    span.len = (int) (end - start);
    symbol = atln_symtab_intern(parser->symtab, parser->arena, span);
    if (symbol < 0) {
        atln_diag_set(parser->diag, ATLN_ERR_OOM, prev.line, prev.column, "symbol table allocation failed");
        return ATLN_ERR_OOM;
    }
    *out_symbol = symbol;
    if (out_span != 0) {
        *out_span = atln_symtab_name(parser->symtab, symbol);
    }
    return ATLN_OK;
}

static ATLN_Result atln_parse_raw_until_colon(ATLN_Parser *parser, int *out_symbol, ATLN_Span *out_span)
{
    const char *start;
    const char *end;
    ATLN_Token prev;
    ATLN_Span span;
    int symbol;
    if (parser->current.kind == ATLN_TK_COLON || parser->current.kind == ATLN_TK_LBRACE) {
        return atln_parser_error(parser, "expected name before block");
    }
    start = parser->current.lexeme.ptr;
    end = start;
    prev = parser->current;
    while (parser->current.kind != ATLN_TK_COLON && parser->current.kind != ATLN_TK_LBRACE && parser->current.kind != ATLN_TK_EOF && parser->current.kind != ATLN_TK_NEWLINE) {
        prev = parser->current;
        end = prev.lexeme.ptr + prev.lexeme.len;
        atln_parser_advance(parser);
    }
    if (parser->current.kind != ATLN_TK_COLON && parser->current.kind != ATLN_TK_LBRACE) {
        return atln_parser_error(parser, "expected ':' or '{' after name");
    }
    span.ptr = start;
    span.len = (int) (end - start);
    symbol = atln_symtab_intern(parser->symtab, parser->arena, span);
    if (symbol < 0) {
        atln_diag_set(parser->diag, ATLN_ERR_OOM, prev.line, prev.column, "symbol table allocation failed");
        return ATLN_ERR_OOM;
    }
    *out_symbol = symbol;
    if (out_span != 0) {
        *out_span = atln_symtab_name(parser->symtab, symbol);
    }
    return ATLN_OK;
}

static ATLN_Result atln_capture_expr(ATLN_Parser *parser, ATLN_Span *out_expr, ATLN_Bool stop_at_property)
{
    const char *start;
    const char *end;
    int depth;
    ATLN_Bool saw;
    ATLN_Token token;
    if (parser == 0 || out_expr == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    start = parser->current.lexeme.ptr;
    end = start;
    depth = 0;
    saw = ATLN_FALSE;
    while (ATLN_TRUE) {
        token = parser->current;
        if (saw && depth <= 0) {
            if (atln_is_expr_stop_token(token.kind)) {
                break;
            }
            if (stop_at_property && atln_is_name_token(token.kind) && parser->registry != 0 && atln_registry_is_property(parser->registry, token.lexeme)) {
                break;
            }
        }
        if (token.kind == ATLN_TK_EOF || token.kind == ATLN_TK_ERROR) {
            break;
        }
        if (token.kind == ATLN_TK_LPAREN || token.kind == ATLN_TK_LBRACKET) {
            depth = depth + 1;
        } else if (token.kind == ATLN_TK_RPAREN || token.kind == ATLN_TK_RBRACKET) {
            depth = depth - 1;
        }
        end = token.lexeme.ptr + token.lexeme.len;
        saw = ATLN_TRUE;
        atln_parser_advance(parser);
        if (depth <= 0 && saw) {
            if (parser->current.kind != ATLN_TK_DOT && parser->current.kind != ATLN_TK_LPAREN && parser->current.kind != ATLN_TK_LBRACKET && parser->current.kind != ATLN_TK_PLUS && parser->current.kind != ATLN_TK_MINUS && parser->current.kind != ATLN_TK_STAR && parser->current.kind != ATLN_TK_SLASH) {
                if (stop_at_property && atln_is_name_token(parser->current.kind) && parser->registry != 0 && atln_registry_is_property(parser->registry, parser->current.lexeme)) {
                    break;
                }
            }
        }
    }
    if (depth != 0) {
        return atln_parser_error(parser, "unterminated expression");
    }
    if (saw == ATLN_FALSE) {
        return atln_parser_error(parser, "expected expression");
    }
    out_expr->ptr = start;
    out_expr->len = (int) (end - start);
    return ATLN_OK;
}

static ATLN_Result atln_parse_value_ex(ATLN_Parser *parser, ATLN_Value *out_value, ATLN_Bool stop_at_property)
{
    ATLN_Token token;
    ATLN_Token next;
    ATLN_Span expr;
    ATLN_Result r;
    int symbol;
    ATLN_Span name_span;
    const char *start;
    const char *end;
    ATLN_Fixed fixed_value;
    ATLN_Span num_span;
    if (out_value == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    token = parser->current;
    if (token.kind == ATLN_TK_NUMBER) {
        next = atln_lexer_peek(&parser->lexer);
        if (atln_is_expr_join_token(next.kind)) {
            r = atln_capture_expr(parser, &expr, stop_at_property);
            if (r != ATLN_OK) return r;
            *out_value = atln_value_expr(expr, token.line, token.column);
            return ATLN_OK;
        }
        *out_value = atln_value_fixed(token.fixed_value, token.lexeme, token.line, token.column);
        atln_parser_advance(parser);
        return ATLN_OK;
    }
    if (token.kind == ATLN_TK_PLUS || token.kind == ATLN_TK_MINUS) {
        next = atln_lexer_peek(&parser->lexer);
        if (next.kind == ATLN_TK_NUMBER) {
            start = token.lexeme.ptr;
            atln_parser_advance(parser);
            token = parser->current;
            end = token.lexeme.ptr + token.lexeme.len;
            num_span.ptr = start;
            num_span.len = (int) (end - start);
            fixed_value = token.fixed_value;
            if (parser->current.kind == ATLN_TK_NUMBER) {
                if (start[0] == '-') {
                    fixed_value = -fixed_value;
                }
                next = atln_lexer_peek(&parser->lexer);
                if (atln_is_expr_join_token(next.kind)) {
                    parser->current.lexeme.ptr = start;
                    parser->current.lexeme.len = num_span.len;
                    r = atln_capture_expr(parser, &expr, stop_at_property);
                    if (r != ATLN_OK) return r;
                    *out_value = atln_value_expr(expr, token.line, token.column);
                    return ATLN_OK;
                }
                *out_value = atln_value_fixed(fixed_value, num_span, token.line, token.column);
                atln_parser_advance(parser);
                return ATLN_OK;
            }
        }
    }
    if (token.kind == ATLN_TK_STRING) {
        *out_value = atln_value_string(token.lexeme, token.line, token.column);
        atln_parser_advance(parser);
        return ATLN_OK;
    }
    if (token.kind == ATLN_TK_LPAREN || token.kind == ATLN_TK_LBRACKET) {
        r = atln_capture_expr(parser, &expr, stop_at_property);
        if (r != ATLN_OK) return r;
        *out_value = atln_value_expr(expr, token.line, token.column);
        return ATLN_OK;
    }
    if (atln_is_name_token(token.kind)) {
        next = atln_lexer_peek(&parser->lexer);
        if (atln_is_expr_join_token(next.kind)) {
            r = atln_capture_expr(parser, &expr, stop_at_property);
            if (r != ATLN_OK) return r;
            *out_value = atln_value_expr(expr, token.line, token.column);
            return ATLN_OK;
        }
        r = atln_parse_name_symbol(parser, &symbol, &name_span);
        if (r != ATLN_OK) {
            return r;
        }
        if (atln_span_eq_cstr(name_span, "True") || atln_span_eq_cstr(name_span, "true")) {
            *out_value = atln_value_bool(ATLN_TRUE, name_span, token.line, token.column);
        } else if (atln_span_eq_cstr(name_span, "False") || atln_span_eq_cstr(name_span, "false")) {
            *out_value = atln_value_bool(ATLN_FALSE, name_span, token.line, token.column);
        } else if (atln_span_eq_cstr(name_span, "None") || atln_span_eq_cstr(name_span, "none")) {
            *out_value = atln_value_none();
            out_value->text = name_span;
            out_value->line = token.line;
            out_value->column = token.column;
        } else {
            *out_value = atln_value_symbol(symbol, name_span, token.line, token.column);
        }
        return ATLN_OK;
    }
    return atln_parser_error(parser, "expected value");
}

static ATLN_Result atln_parse_value(ATLN_Parser *parser, ATLN_Value *out_value)
{
    return atln_parse_value_ex(parser, out_value, ATLN_FALSE);
}

static ATLN_Result atln_parse_prop_value(ATLN_Parser *parser, ATLN_Value *out_value)
{
    return atln_parse_value_ex(parser, out_value, ATLN_TRUE);
}

static ATLN_Result atln_parse_prop_after_name(ATLN_Parser *parser, int property_symbol, ATLN_AstProp **out_prop)
{
    ATLN_Value value;
    ATLN_AstProp *prop;
    ATLN_Result r;
    r = atln_parse_prop_value(parser, &value);
    if (r != ATLN_OK) {
        return r;
    }
    prop = atln_ast_prop_new(parser->arena, property_symbol, value);
    if (prop == 0) {
        atln_diag_set(parser->diag, ATLN_ERR_OOM, value.line, value.column, "property allocation failed");
        return ATLN_ERR_OOM;
    }
    while (parser->current.kind == ATLN_TK_KW_KNOT) {
        if (prop->knot_count >= ATLN_MAX_KNOTS) {
            atln_diag_set(parser->diag, ATLN_ERR_PARSE, parser->current.line, parser->current.column, "too many spline knots");
            return ATLN_ERR_PARSE;
        }
        atln_parser_advance(parser);
        r = atln_parse_prop_value(parser, &prop->knots[prop->knot_count]);
        if (r != ATLN_OK) {
            return r;
        }
        prop->knot_count = prop->knot_count + 1;
    }
    if (parser->current.kind == ATLN_TK_KW_CLOCKWISE || parser->current.kind == ATLN_TK_KW_COUNTERCLOCKWISE) {
        prop->circular_mode = (parser->current.kind == ATLN_TK_KW_CLOCKWISE) ? 1 : 2;
        atln_parser_advance(parser);
        if (parser->current.kind == ATLN_TK_KW_CIRCLES) {
            atln_parser_advance(parser);
            r = atln_parse_prop_value(parser, &prop->circles);
            if (r != ATLN_OK) {
                return r;
            }
        }
    }
    *out_prop = prop;
    return ATLN_OK;
}

static ATLN_Result atln_parse_prop_list_into_stmt(ATLN_Parser *parser, ATLN_AstStmt *stmt, ATLN_Bool interp)
{
    int symbol;
    ATLN_Span span;
    ATLN_AstProp *prop;
    ATLN_Result r;
    while (atln_is_eol_token(parser->current.kind) == ATLN_FALSE && parser->current.kind != ATLN_TK_COLON) {
        if (atln_is_name_token(parser->current.kind) == ATLN_FALSE) {
            return atln_parser_error(parser, "expected property name");
        }
        r = atln_parse_name_symbol(parser, &symbol, &span);
        if (r != ATLN_OK) {
            return r;
        }
        (void) span;
        r = atln_parse_prop_after_name(parser, symbol, &prop);
        if (r != ATLN_OK) {
            return r;
        }
        if (interp) {
            atln_ast_interp_prop_append(stmt, prop);
        } else {
            atln_ast_prop_append(stmt, prop);
        }
    }
    return ATLN_OK;
}

static ATLN_Result atln_parse_suite(ATLN_Parser *parser, ATLN_AstBlock *out_block);
static ATLN_Result atln_parse_statement(ATLN_Parser *parser, ATLN_AstStmt **out_stmt);

static ATLN_Result atln_parse_suite_until(ATLN_Parser *parser, ATLN_AstBlock *out_block, ATLN_TokenKind end_kind, ATLN_Bool skip_indent_tokens, ATLN_Bool stop_at_top_unit)
{
    ATLN_AstStmt *stmt;
    ATLN_Result r;
    out_block->first = 0;
    out_block->last = 0;
    out_block->stmt_count = 0;
    while (parser->current.kind != ATLN_TK_EOF) {
        atln_skip_suite_separators(parser, skip_indent_tokens);
        if (parser->current.kind == end_kind) {
            break;
        }
        if (end_kind == ATLN_TK_EOF && parser->current.kind == ATLN_TK_RBRACE) {
            break;
        }
        if (end_kind == ATLN_TK_DEDENT && parser->current.kind == ATLN_TK_DEDENT) {
            break;
        }
        if (end_kind == ATLN_TK_RBRACE && parser->current.kind == ATLN_TK_RBRACE) {
            break;
        }
        if (stop_at_top_unit && out_block->stmt_count > 0 && parser->current.column == 1 && atln_is_top_unit_token(parser->current.kind)) {
            break;
        }
        r = atln_parse_statement(parser, &stmt);
        if (r != ATLN_OK) {
            return r;
        }
        atln_ast_block_append(out_block, stmt);
        if (atln_is_separator_token(parser->current.kind)) {
            atln_parser_advance(parser);
        } else if (parser->current.kind == end_kind || parser->current.kind == ATLN_TK_EOF || parser->current.kind == ATLN_TK_RBRACE || parser->current.kind == ATLN_TK_DEDENT) {
            ;
        } else {
            ;
        }
    }
    if (end_kind == ATLN_TK_DEDENT) {
        return atln_expect(parser, ATLN_TK_DEDENT, "expected dedent after ATL block");
    }
    if (end_kind == ATLN_TK_RBRACE) {
        return atln_expect(parser, ATLN_TK_RBRACE, "expected '}' after ATL block");
    }
    return ATLN_OK;
}

static ATLN_Result atln_parse_inline_suite(ATLN_Parser *parser, ATLN_AstBlock *out_block)
{
    ATLN_AstStmt *stmt;
    ATLN_Result r;
    out_block->first = 0;
    out_block->last = 0;
    out_block->stmt_count = 0;
    while (parser->current.kind != ATLN_TK_EOF && parser->current.kind != ATLN_TK_NEWLINE && parser->current.kind != ATLN_TK_DEDENT && parser->current.kind != ATLN_TK_RBRACE) {
        if (parser->current.kind == ATLN_TK_SEMICOLON) {
            atln_parser_advance(parser);
        } else {
            r = atln_parse_statement(parser, &stmt);
            if (r != ATLN_OK) return r;
            atln_ast_block_append(out_block, stmt);
            if (parser->current.kind == ATLN_TK_SEMICOLON) {
                atln_parser_advance(parser);
            } else if (parser->current.kind != ATLN_TK_NEWLINE && parser->current.kind != ATLN_TK_DEDENT && parser->current.kind != ATLN_TK_RBRACE && parser->current.kind != ATLN_TK_EOF) {
                return atln_parser_error(parser, "expected ';' or newline");
            }
        }
    }
    return ATLN_OK;
}

static ATLN_Result atln_parse_colon_suite(ATLN_Parser *parser, ATLN_AstBlock *out_block)
{
    ATLN_Result r;
    if (parser->current.kind == ATLN_TK_LBRACE) {
        atln_parser_advance(parser);
        return atln_parse_suite_until(parser, out_block, ATLN_TK_RBRACE, ATLN_TRUE, ATLN_FALSE);
    }
    r = atln_expect(parser, ATLN_TK_COLON, "expected ':'");
    if (r != ATLN_OK) {
        return r;
    }
    if (parser->current.kind == ATLN_TK_LBRACE) {
        atln_parser_advance(parser);
        return atln_parse_suite_until(parser, out_block, ATLN_TK_RBRACE, ATLN_TRUE, ATLN_FALSE);
    }
    if (parser->current.kind == ATLN_TK_NEWLINE) {
        atln_parser_advance(parser);
        if (parser->current.kind == ATLN_TK_LBRACE) {
            atln_parser_advance(parser);
            return atln_parse_suite_until(parser, out_block, ATLN_TK_RBRACE, ATLN_TRUE, ATLN_FALSE);
        }
        if (parser->current.kind == ATLN_TK_INDENT) {
            atln_parser_advance(parser);
            return atln_parse_suite(parser, out_block);
        }
        return atln_parse_suite_until(parser, out_block, ATLN_TK_EOF, ATLN_TRUE, ATLN_TRUE);
    }
    return atln_parse_inline_suite(parser, out_block);
}

static ATLN_Result atln_parse_parallel(ATLN_Parser *parser, ATLN_AstStmt **out_stmt)
{
    ATLN_AstStmt *stmt;
    ATLN_AstBranch *branch;
    ATLN_Result r;
    stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_PARALLEL, parser->current.line, parser->current.column);
    if (stmt == 0) {
        atln_diag_set(parser->diag, ATLN_ERR_OOM, parser->current.line, parser->current.column, "parallel allocation failed");
        return ATLN_ERR_OOM;
    }
    while (parser->current.kind == ATLN_TK_KW_PARALLEL) {
        branch = atln_ast_branch_new(parser->arena, parser->current.line, parser->current.column);
        if (branch == 0) {
            atln_diag_set(parser->diag, ATLN_ERR_OOM, parser->current.line, parser->current.column, "parallel branch allocation failed");
            return ATLN_ERR_OOM;
        }
        atln_parser_advance(parser);
        r = atln_parse_colon_suite(parser, &branch->block);
        if (r != ATLN_OK) {
            return r;
        }
        atln_ast_branch_append(stmt, branch);
        atln_skip_suite_separators(parser, ATLN_FALSE);
    }
    *out_stmt = stmt;
    return ATLN_OK;
}

static ATLN_Result atln_parse_choice(ATLN_Parser *parser, ATLN_AstStmt **out_stmt)
{
    ATLN_AstStmt *stmt;
    ATLN_AstBranch *branch;
    ATLN_Result r;
    stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_CHOICE, parser->current.line, parser->current.column);
    if (stmt == 0) {
        atln_diag_set(parser->diag, ATLN_ERR_OOM, parser->current.line, parser->current.column, "choice allocation failed");
        return ATLN_ERR_OOM;
    }
    while (parser->current.kind == ATLN_TK_KW_CHOICE) {
        branch = atln_ast_branch_new(parser->arena, parser->current.line, parser->current.column);
        if (branch == 0) {
            atln_diag_set(parser->diag, ATLN_ERR_OOM, parser->current.line, parser->current.column, "choice branch allocation failed");
            return ATLN_ERR_OOM;
        }
        atln_parser_advance(parser);
        if (parser->current.kind != ATLN_TK_COLON && parser->current.kind != ATLN_TK_LBRACE) {
            r = atln_parse_value(parser, &branch->weight);
            if (r != ATLN_OK) {
                return r;
            }
        }
        r = atln_parse_colon_suite(parser, &branch->block);
        if (r != ATLN_OK) {
            return r;
        }
        atln_ast_branch_append(stmt, branch);
        atln_skip_suite_separators(parser, ATLN_FALSE);
    }
    *out_stmt = stmt;
    return ATLN_OK;
}

static ATLN_Result atln_parse_on(ATLN_Parser *parser, ATLN_AstStmt **out_stmt)
{
    ATLN_AstStmt *stmt;
    ATLN_AstNameList *first;
    ATLN_AstNameList *last;
    ATLN_AstNameList *name_node;
    int symbol;
    ATLN_Span span;
    ATLN_Result r;
    stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_ON, parser->current.line, parser->current.column);
    if (stmt == 0) {
        atln_diag_set(parser->diag, ATLN_ERR_OOM, parser->current.line, parser->current.column, "on allocation failed");
        return ATLN_ERR_OOM;
    }
    atln_parser_advance(parser);
    first = 0;
    last = 0;
    while (ATLN_TRUE) {
        r = atln_parse_name_symbol(parser, &symbol, &span);
        if (r != ATLN_OK) {
            return r;
        }
        name_node = atln_ast_name_new(parser->arena, symbol);
        if (name_node == 0) {
            atln_diag_set(parser->diag, ATLN_ERR_OOM, parser->current.line, parser->current.column, "event name allocation failed");
            return ATLN_ERR_OOM;
        }
        if (last == 0) {
            first = name_node;
            last = name_node;
        } else {
            last->next = name_node;
            last = name_node;
        }
        if (parser->current.kind != ATLN_TK_COMMA) {
            break;
        }
        atln_parser_advance(parser);
    }
    stmt->as.on_stmt.events = first;
    r = atln_parse_colon_suite(parser, &stmt->as.on_stmt.block);
    if (r != ATLN_OK) {
        return r;
    }
    *out_stmt = stmt;
    return ATLN_OK;
}

static ATLN_Result atln_parse_interp_block_props_inner(ATLN_Parser *parser, ATLN_AstStmt *stmt, ATLN_TokenKind end_kind, ATLN_Bool skip_indent_tokens)
{
    ATLN_Result r;
    while (parser->current.kind != ATLN_TK_EOF) {
        atln_skip_suite_separators(parser, skip_indent_tokens);
        if (parser->current.kind == end_kind) {
            break;
        }
        r = atln_parse_prop_list_into_stmt(parser, stmt, ATLN_TRUE);
        if (r != ATLN_OK) {
            return r;
        }
        if (atln_is_separator_token(parser->current.kind)) {
            atln_parser_advance(parser);
        } else if (parser->current.kind != end_kind && parser->current.kind != ATLN_TK_EOF) {
            return atln_parser_error(parser, "expected interpolation property separator");
        }
    }
    if (end_kind == ATLN_TK_DEDENT) {
        return atln_expect(parser, ATLN_TK_DEDENT, "expected dedent after interpolation property block");
    }
    if (end_kind == ATLN_TK_RBRACE) {
        return atln_expect(parser, ATLN_TK_RBRACE, "expected '}' after interpolation property block");
    }
    return ATLN_OK;
}

static ATLN_Result atln_parse_interp_block_props(ATLN_Parser *parser, ATLN_AstStmt *stmt)
{
    ATLN_Result r;
    r = atln_expect(parser, ATLN_TK_COLON, "expected ':' after interpolation duration");
    if (r != ATLN_OK) {
        return r;
    }
    if (parser->current.kind == ATLN_TK_LBRACE) {
        atln_parser_advance(parser);
        return atln_parse_interp_block_props_inner(parser, stmt, ATLN_TK_RBRACE, ATLN_TRUE);
    }
    if (parser->current.kind == ATLN_TK_NEWLINE) {
        atln_parser_advance(parser);
        if (parser->current.kind == ATLN_TK_LBRACE) {
            atln_parser_advance(parser);
            return atln_parse_interp_block_props_inner(parser, stmt, ATLN_TK_RBRACE, ATLN_TRUE);
        }
        if (parser->current.kind == ATLN_TK_INDENT) {
            atln_parser_advance(parser);
            return atln_parse_interp_block_props_inner(parser, stmt, ATLN_TK_DEDENT, ATLN_FALSE);
        }
        return atln_parse_interp_block_props_inner(parser, stmt, ATLN_TK_EOF, ATLN_TRUE);
    }
    return atln_parse_prop_list_into_stmt(parser, stmt, ATLN_TRUE);
}

static ATLN_Result atln_parse_interpolation_from_warper(ATLN_Parser *parser, ATLN_Value warper, ATLN_AstStmt **out_stmt)
{
    ATLN_AstStmt *stmt;
    ATLN_Result r;
    stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_INTERP, warper.line, warper.column);
    if (stmt == 0) {
        atln_diag_set(parser->diag, ATLN_ERR_OOM, warper.line, warper.column, "interpolation allocation failed");
        return ATLN_ERR_OOM;
    }
    stmt->as.interp_stmt.warper = warper;
    r = atln_parse_prop_value(parser, &stmt->as.interp_stmt.duration);
    if (r != ATLN_OK) {
        return r;
    }
    if (parser->current.kind == ATLN_TK_COLON) {
        r = atln_parse_interp_block_props(parser, stmt);
        if (r != ATLN_OK) {
            return r;
        }
    } else {
        r = atln_parse_prop_list_into_stmt(parser, stmt, ATLN_TRUE);
        if (r != ATLN_OK) {
            return r;
        }
    }
    if (stmt->as.interp_stmt.prop_count <= 0) {
        atln_diag_set(parser->diag, ATLN_ERR_PARSE, stmt->line, stmt->column, "interpolation needs at least one property");
        return ATLN_ERR_PARSE;
    }
    *out_stmt = stmt;
    return ATLN_OK;
}

static ATLN_Result atln_parse_pause_or_pause_warper(ATLN_Parser *parser, ATLN_AstStmt **out_stmt)
{
    ATLN_Token pause_token;
    ATLN_Value first_value;
    ATLN_Value warper;
    ATLN_AstStmt *stmt;
    ATLN_Result r;
    int symbol;
    pause_token = parser->current;
    symbol = atln_symtab_intern(parser->symtab, parser->arena, pause_token.lexeme);
    if (symbol < 0) {
        atln_diag_set(parser->diag, ATLN_ERR_OOM, pause_token.line, pause_token.column, "symbol allocation failed");
        return ATLN_ERR_OOM;
    }
    atln_parser_advance(parser);
    r = atln_parse_value(parser, &first_value);
    if (r != ATLN_OK) {
        return r;
    }
    if (atln_is_eol_token(parser->current.kind)) {
        stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_PAUSE, pause_token.line, pause_token.column);
        if (stmt == 0) {
            atln_diag_set(parser->diag, ATLN_ERR_OOM, pause_token.line, pause_token.column, "pause allocation failed");
            return ATLN_ERR_OOM;
        }
        stmt->as.pause_stmt.duration = first_value;
        *out_stmt = stmt;
        return ATLN_OK;
    }
    warper = atln_value_symbol(symbol, atln_symtab_name(parser->symtab, symbol), pause_token.line, pause_token.column);
    stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_INTERP, pause_token.line, pause_token.column);
    if (stmt == 0) {
        atln_diag_set(parser->diag, ATLN_ERR_OOM, pause_token.line, pause_token.column, "interpolation allocation failed");
        return ATLN_ERR_OOM;
    }
    stmt->as.interp_stmt.warper = warper;
    stmt->as.interp_stmt.duration = first_value;
    r = atln_parse_prop_list_into_stmt(parser, stmt, ATLN_TRUE);
    if (r != ATLN_OK) {
        return r;
    }
    *out_stmt = stmt;
    return ATLN_OK;
}

static ATLN_Result atln_parse_statement(ATLN_Parser *parser, ATLN_AstStmt **out_stmt)
{
    ATLN_AstStmt *stmt;
    ATLN_AstProp *prop;
    ATLN_Result r;
    ATLN_Token token;
    ATLN_Token next;
    ATLN_Value warper;
    int symbol;
    ATLN_Span span;
    token = parser->current;
    if (token.kind == ATLN_TK_KW_PASS) {
        stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_PASS, token.line, token.column);
        if (stmt == 0) return ATLN_ERR_OOM;
        atln_parser_advance(parser);
        *out_stmt = stmt;
        return ATLN_OK;
    }
    if (token.kind == ATLN_TK_KW_ANIMATION) {
        stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_ANIMATION, token.line, token.column);
        if (stmt == 0) return ATLN_ERR_OOM;
        atln_parser_advance(parser);
        *out_stmt = stmt;
        return ATLN_OK;
    }
    if (token.kind == ATLN_TK_KW_PAUSE) {
        return atln_parse_pause_or_pause_warper(parser, out_stmt);
    }
    if (token.kind == ATLN_TK_NUMBER || token.kind == ATLN_TK_PLUS || token.kind == ATLN_TK_MINUS) {
        stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_PAUSE, token.line, token.column);
        if (stmt == 0) return ATLN_ERR_OOM;
        r = atln_parse_value(parser, &stmt->as.pause_stmt.duration);
        if (r != ATLN_OK) return r;
        *out_stmt = stmt;
        return ATLN_OK;
    }
    if (token.kind == ATLN_TK_KW_REPEAT) {
        stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_REPEAT, token.line, token.column);
        if (stmt == 0) return ATLN_ERR_OOM;
        atln_parser_advance(parser);
        if (atln_is_eol_token(parser->current.kind) == ATLN_FALSE) {
            stmt->as.repeat_stmt.has_count = ATLN_TRUE;
            r = atln_parse_value(parser, &stmt->as.repeat_stmt.count);
            if (r != ATLN_OK) return r;
        }
        *out_stmt = stmt;
        return ATLN_OK;
    }
    if (token.kind == ATLN_TK_KW_BLOCK) {
        stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_BLOCK, token.line, token.column);
        if (stmt == 0) return ATLN_ERR_OOM;
        atln_parser_advance(parser);
        r = atln_parse_colon_suite(parser, &stmt->as.block_stmt.block);
        if (r != ATLN_OK) return r;
        *out_stmt = stmt;
        return ATLN_OK;
    }
    if (token.kind == ATLN_TK_KW_PARALLEL) {
        return atln_parse_parallel(parser, out_stmt);
    }
    if (token.kind == ATLN_TK_KW_CHOICE) {
        return atln_parse_choice(parser, out_stmt);
    }
    if (token.kind == ATLN_TK_KW_ON) {
        return atln_parse_on(parser, out_stmt);
    }
    if (token.kind == ATLN_TK_KW_CONTAINS) {
        atln_parser_advance(parser);
        if (parser->current.kind == ATLN_TK_COLON || parser->current.kind == ATLN_TK_LBRACE) {
            stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_CONTAINS_BLOCK, token.line, token.column);
            if (stmt == 0) return ATLN_ERR_OOM;
            r = atln_parse_colon_suite(parser, &stmt->as.contains_block_stmt.block);
            if (r != ATLN_OK) return r;
        } else {
            stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_CONTAINS_INLINE, token.line, token.column);
            if (stmt == 0) return ATLN_ERR_OOM;
            r = atln_parse_value(parser, &stmt->as.contains_inline_stmt.child);
            if (r != ATLN_OK) return r;
        }
        *out_stmt = stmt;
        return ATLN_OK;
    }
    if (token.kind == ATLN_TK_KW_FUNCTION) {
        stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_FUNCTION, token.line, token.column);
        if (stmt == 0) return ATLN_ERR_OOM;
        atln_parser_advance(parser);
        r = atln_parse_value(parser, &stmt->as.function_stmt.function);
        if (r != ATLN_OK) return r;
        *out_stmt = stmt;
        return ATLN_OK;
    }
    if (token.kind == ATLN_TK_KW_TIME) {
        stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_TIME, token.line, token.column);
        if (stmt == 0) return ATLN_ERR_OOM;
        atln_parser_advance(parser);
        r = atln_parse_value(parser, &stmt->as.time_stmt.value);
        if (r != ATLN_OK) return r;
        *out_stmt = stmt;
        return ATLN_OK;
    }
    if (token.kind == ATLN_TK_KW_EVENT) {
        stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_EVENT, token.line, token.column);
        if (stmt == 0) return ATLN_ERR_OOM;
        atln_parser_advance(parser);
        r = atln_parse_name_symbol(parser, &symbol, &span);
        if (r != ATLN_OK) return r;
        stmt->as.event_stmt.event_symbol = symbol;
        *out_stmt = stmt;
        return ATLN_OK;
    }
    if (token.kind == ATLN_TK_KW_WARP) {
        atln_parser_advance(parser);
        r = atln_parse_value(parser, &warper);
        if (r != ATLN_OK) return r;
        return atln_parse_interpolation_from_warper(parser, warper, out_stmt);
    }
    if (token.kind == ATLN_TK_STRING || token.kind == ATLN_TK_LPAREN || token.kind == ATLN_TK_LBRACKET) {
        stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_DISPLAYABLE, token.line, token.column);
        if (stmt == 0) return ATLN_ERR_OOM;
        r = atln_parse_value(parser, &stmt->as.displayable_stmt.child);
        if (r != ATLN_OK) return r;
        if (parser->current.kind == ATLN_TK_KW_WITH) {
            stmt->as.displayable_stmt.has_transition = ATLN_TRUE;
            atln_parser_advance(parser);
            r = atln_parse_value(parser, &stmt->as.displayable_stmt.transition);
            if (r != ATLN_OK) return r;
        }
        *out_stmt = stmt;
        return ATLN_OK;
    }
    if (atln_is_name_token(token.kind)) {
        if (parser->registry != 0 && atln_registry_is_warper(parser->registry, token.lexeme)) {
            r = atln_parse_name_symbol(parser, &symbol, &span);
            if (r != ATLN_OK) return r;
            warper = atln_value_symbol(symbol, span, token.line, token.column);
            return atln_parse_interpolation_from_warper(parser, warper, out_stmt);
        }
        r = atln_parse_name_symbol(parser, &symbol, &span);
        if (r != ATLN_OK) return r;
        next = parser->current;
        if (atln_is_eol_token(next.kind) || next.kind == ATLN_TK_KW_WITH) {
            stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_TRANSFORM_EXPR, token.line, token.column);
            if (stmt == 0) return ATLN_ERR_OOM;
            stmt->as.transform_expr_stmt.transform = atln_value_symbol(symbol, span, token.line, token.column);
            *out_stmt = stmt;
            return ATLN_OK;
        }
        stmt = atln_ast_stmt_new(parser->arena, ATLN_AST_STMT_PROP, token.line, token.column);
        if (stmt == 0) return ATLN_ERR_OOM;
        r = atln_parse_prop_after_name(parser, symbol, &prop);
        if (r != ATLN_OK) return r;
        atln_ast_prop_append(stmt, prop);
        r = atln_parse_prop_list_into_stmt(parser, stmt, ATLN_FALSE);
        if (r != ATLN_OK) return r;
        *out_stmt = stmt;
        return ATLN_OK;
    }
    return atln_parser_error(parser, "unknown ATL statement");
}

static ATLN_Result atln_parse_suite(ATLN_Parser *parser, ATLN_AstBlock *out_block)
{
    return atln_parse_suite_until(parser, out_block, ATLN_TK_DEDENT, ATLN_FALSE, ATLN_FALSE);
}

static ATLN_Result atln_parse_unit(ATLN_Parser *parser, ATLN_AstUnit **out_unit)
{
    ATLN_Token token;
    ATLN_AstUnitKind kind;
    ATLN_AstUnit *unit;
    ATLN_Result r;
    ATLN_Span span;
    int symbol;
    token = parser->current;
    if (token.kind == ATLN_TK_KW_TRANSFORM) {
        kind = ATLN_AST_UNIT_TRANSFORM;
    } else if (token.kind == ATLN_TK_KW_IMAGE) {
        kind = ATLN_AST_UNIT_IMAGE;
    } else if (token.kind == ATLN_TK_KW_SHOW) {
        kind = ATLN_AST_UNIT_SHOW;
    } else if (token.kind == ATLN_TK_KW_SCENE) {
        kind = ATLN_AST_UNIT_SCENE;
    } else {
        return atln_parser_error(parser, "expected transform, image, show, or scene unit");
    }
    unit = atln_ast_unit_new(parser->arena, kind, token.line, token.column);
    if (unit == 0) {
        atln_diag_set(parser->diag, ATLN_ERR_OOM, token.line, token.column, "unit allocation failed");
        return ATLN_ERR_OOM;
    }
    atln_parser_advance(parser);
    if (kind == ATLN_AST_UNIT_TRANSFORM) {
        r = atln_parse_name_symbol(parser, &symbol, &span);
        if (r != ATLN_OK) {
            return r;
        }
        unit->name_symbol = symbol;
        unit->name_text = span;
        if (parser->current.kind == ATLN_TK_LPAREN) {
            ATLN_Token open_token;
            open_token = parser->current;
            r = atln_lexer_capture_parenthesized(&parser->lexer, &open_token, &unit->params_text);
            if (r != ATLN_OK) {
                atln_diag_set(parser->diag, ATLN_ERR_LEX, open_token.line, open_token.column, parser->lexer.diag.message);
                return r;
            }
            atln_parser_advance(parser);
        }
        r = atln_parse_colon_suite(parser, &unit->block);
        if (r != ATLN_OK) {
            return r;
        }
    } else {
        r = atln_parse_raw_until_colon(parser, &symbol, &span);
        if (r != ATLN_OK) {
            return r;
        }
        unit->name_symbol = symbol;
        unit->name_text = span;
        r = atln_parse_colon_suite(parser, &unit->block);
        if (r != ATLN_OK) {
            return r;
        }
    }
    *out_unit = unit;
    return ATLN_OK;
}

void atln_parser_init(ATLN_Parser *parser, ATLN_Arena *arena, ATLN_Symtab *symtab, const ATLN_Registry *registry, const char *source, int source_length, ATLN_Diagnostic *diag)
{
    if (parser == 0) {
        return;
    }
    parser->arena = arena;
    parser->symtab = symtab;
    parser->registry = registry;
    parser->diag = diag;
    atln_lexer_init(&parser->lexer, source, source_length);
    atln_parser_advance(parser);
}

ATLN_Result atln_parse_program(ATLN_Parser *parser, ATLN_AstProgram *out_program)
{
    ATLN_AstUnit *unit;
    ATLN_Result r;
    if (parser == 0 || out_program == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    out_program->first = 0;
    out_program->last = 0;
    out_program->unit_count = 0;
    atln_skip_newlines(parser);
    while (parser->current.kind != ATLN_TK_EOF) {
        r = atln_parse_unit(parser, &unit);
        if (r != ATLN_OK) {
            return r;
        }
        atln_ast_program_append(out_program, unit);
        atln_skip_newlines(parser);
    }
    return ATLN_OK;
}
