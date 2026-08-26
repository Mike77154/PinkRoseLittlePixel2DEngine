#include "parser.h"

#include <stdio.h>
#include <string.h>

static const Token *parser_peek(Parser *parser)
{
    return &parser->tokens->items[parser->pos];
}

static const Token *parser_advance(Parser *parser)
{
    const Token *tok;
    tok = parser_peek(parser);
    if (tok->kind != TOK_EOF) {
        ++parser->pos;
    }
    return tok;
}
static int parser_expect(Parser *parser, TokenKind kind, const char *what)
{
    const Token *tok;
    tok = parser_peek(parser);
    if (tok->kind != kind) {
        sprintf(parser->error, "line %d: expected %s, got %s",
            tok->line, what, token_kind_name(tok->kind));
        return 0;
    }
    parser_advance(parser);
    return 1;
}

static int parser_expect_ident(Parser *parser, int *out_sym)
{
    const Token *tok;
    tok = parser_peek(parser);
    if (tok->kind != TOK_IDENT) {
        sprintf(parser->error, "line %d: expected identifier, got %s",
            tok->line, token_kind_name(tok->kind));
        return 0;
    }
    *out_sym = tok->sym;
    parser_advance(parser);
    return 1;
}

static int parser_expect_paren(Parser *parser, int *out_sym)
{
    const Token *tok;
    tok = parser_peek(parser);
    if (tok->kind != TOK_PAREN_TEXT) {
        sprintf(parser->error, "line %d: expected parenthesized text, got %s",
            tok->line, token_kind_name(tok->kind));
        return 0;
    }
    *out_sym = tok->sym;
    parser_advance(parser);
    return 1;
}

static Assign *parser_new_assign(Parser *parser, int key_sym, int value_sym)
{
    Assign *assign;
    assign = (Assign *)arena_alloc(parser->arena, sizeof(Assign), sizeof(void *));
    if (assign == (Assign *)0) {
        sprintf(parser->error, "arena exhausted while building assignment node");
        return (Assign *)0;
    }
    assign->key_sym = key_sym;
    assign->value_sym = value_sym;
    assign->next = (Assign *)0;
    return assign;
}

static ModuleDecl *parser_new_module(Parser *parser, int name_sym, int preset_sym)
{
    ModuleDecl *module;
    module = (ModuleDecl *)arena_alloc(parser->arena, sizeof(ModuleDecl), sizeof(void *));
    if (module == (ModuleDecl *)0) {
        sprintf(parser->error, "arena exhausted while building module node");
        return (ModuleDecl *)0;
    }
    module->name_sym = name_sym;
    module->preset_sym = preset_sym;
    module->fields = (Assign *)0;
    module->next = (ModuleDecl *)0;
    return module;
}

static StatePatch *parser_new_patch(Parser *parser, int module_sym)
{
    StatePatch *patch;
    patch = (StatePatch *)arena_alloc(parser->arena, sizeof(StatePatch), sizeof(void *));
    if (patch == (StatePatch *)0) {
        sprintf(parser->error, "arena exhausted while building state patch node");
        return (StatePatch *)0;
    }
    patch->module_sym = module_sym;
    patch->fields = (Assign *)0;
    patch->next = (StatePatch *)0;
    return patch;
}

static StateDecl *parser_new_state(Parser *parser, int name_sym)
{
    StateDecl *state;
    state = (StateDecl *)arena_alloc(parser->arena, sizeof(StateDecl), sizeof(void *));
    if (state == (StateDecl *)0) {
        sprintf(parser->error, "arena exhausted while building state node");
        return (StateDecl *)0;
    }
    state->name_sym = name_sym;
    state->patches = (StatePatch *)0;
    state->next = (StateDecl *)0;
    return state;
}

static RuleDecl *parser_new_rule(Parser *parser, int cond_sym, int action_sym)
{
    RuleDecl *rule;
    rule = (RuleDecl *)arena_alloc(parser->arena, sizeof(RuleDecl), sizeof(void *));
    if (rule == (RuleDecl *)0) {
        sprintf(parser->error, "arena exhausted while building rule node");
        return (RuleDecl *)0;
    }
    rule->cond_sym = cond_sym;
    rule->action_sym = action_sym;
    rule->next = (RuleDecl *)0;
    return rule;
}

static ProfileDecl *parser_new_profile(Parser *parser, int name_sym, int host_sym)
{
    ProfileDecl *profile;
    profile = (ProfileDecl *)arena_alloc(parser->arena, sizeof(ProfileDecl), sizeof(void *));
    if (profile == (ProfileDecl *)0) {
        sprintf(parser->error, "arena exhausted while building profile node");
        return (ProfileDecl *)0;
    }
    profile->name_sym = name_sym;
    profile->host_sym = host_sym;
    profile->target_sym = 0;
    profile->modules = (ModuleDecl *)0;
    profile->states = (StateDecl *)0;
    profile->rules = (RuleDecl *)0;
    profile->next = (ProfileDecl *)0;
    return profile;
}

static int parser_append_assign(Assign **head, Assign *assign)
{
    Assign *tail;
    if (*head == (Assign *)0) {
        *head = assign;
        return 1;
    }
    tail = *head;
    while (tail->next != (Assign *)0) {
        tail = tail->next;
    }
    tail->next = assign;
    return 1;
}

static int parser_parse_assignments(Parser *parser, Assign **out_head)
{
    if (!parser_expect(parser, TOK_INDENT, "indent")) {
        return 0;
    }

    while (parser_peek(parser)->kind != TOK_DEDENT && parser_peek(parser)->kind != TOK_EOF) {
        int key_sym;
        const Token *value_tok;
        Assign *assign;

        if (!parser_expect_ident(parser, &key_sym)) {
            return 0;
        }
        if (!parser_expect(parser, TOK_EQUALS, "'='")) {
            return 0;
        }
        value_tok = parser_peek(parser);
        if (value_tok->kind != TOK_VALUE_TEXT) {
            sprintf(parser->error, "line %d: expected assignment value", value_tok->line);
            return 0;
        }
        parser_advance(parser);
        if (!parser_expect(parser, TOK_NEWLINE, "newline")) {
            return 0;
        }

        assign = parser_new_assign(parser, key_sym, value_tok->sym);
        if (assign == (Assign *)0) {
            return 0;
        }
        parser_append_assign(out_head, assign);
    }

    if (!parser_expect(parser, TOK_DEDENT, "dedent")) {
        return 0;
    }
    return 1;
}

static int parser_parse_module(Parser *parser, ModuleDecl **out_head)
{
    int name_sym;
    int preset_sym;
    ModuleDecl *module;
    ModuleDecl *tail;

    if (!parser_expect_ident(parser, &name_sym)) {
        return 0;
    }
    if (!parser_expect(parser, TOK_COLON, "':'")) {
        return 0;
    }

    preset_sym = 0;
    if (parser_peek(parser)->kind == TOK_PAREN_TEXT) {
        preset_sym = parser_peek(parser)->sym;
        parser_advance(parser);
    }

    if (!parser_expect(parser, TOK_NEWLINE, "newline")) {
        return 0;
    }

    module = parser_new_module(parser, name_sym, preset_sym);
    if (module == (ModuleDecl *)0) {
        return 0;
    }

    if (parser_peek(parser)->kind == TOK_INDENT) {
        if (!parser_parse_assignments(parser, &module->fields)) {
            return 0;
        }
    }

    if (*out_head == (ModuleDecl *)0) {
        *out_head = module;
    } else {
        tail = *out_head;
        while (tail->next != (ModuleDecl *)0) {
            tail = tail->next;
        }
        tail->next = module;
    }

    return 1;
}

static int parser_parse_state(Parser *parser, StateDecl **out_head)
{
    int name_sym;
    StateDecl *state;
    StateDecl *state_tail;

    if (!parser_expect(parser, TOK_STATE, "'state'")) {
        return 0;
    }
    if (!parser_expect_paren(parser, &name_sym)) {
        return 0;
    }
    if (!parser_expect(parser, TOK_COLON, "':'")) {
        return 0;
    }
    if (!parser_expect(parser, TOK_NEWLINE, "newline")) {
        return 0;
    }
    if (!parser_expect(parser, TOK_INDENT, "indent")) {
        return 0;
    }

    state = parser_new_state(parser, name_sym);
    if (state == (StateDecl *)0) {
        return 0;
    }

    while (parser_peek(parser)->kind != TOK_DEDENT && parser_peek(parser)->kind != TOK_EOF) {
        int module_sym;
        StatePatch *patch;
        StatePatch *patch_tail;

        if (!parser_expect_ident(parser, &module_sym)) {
            return 0;
        }
        if (!parser_expect(parser, TOK_COLON, "':'")) {
            return 0;
        }
        if (!parser_expect(parser, TOK_NEWLINE, "newline")) {
            return 0;
        }

        patch = parser_new_patch(parser, module_sym);
        if (patch == (StatePatch *)0) {
            return 0;
        }

        if (!parser_parse_assignments(parser, &patch->fields)) {
            return 0;
        }

        if (state->patches == (StatePatch *)0) {
            state->patches = patch;
        } else {
            patch_tail = state->patches;
            while (patch_tail->next != (StatePatch *)0) {
                patch_tail = patch_tail->next;
            }
            patch_tail->next = patch;
        }
    }

    if (!parser_expect(parser, TOK_DEDENT, "dedent")) {
        return 0;
    }

    if (*out_head == (StateDecl *)0) {
        *out_head = state;
    } else {
        state_tail = *out_head;
        while (state_tail->next != (StateDecl *)0) {
            state_tail = state_tail->next;
        }
        state_tail->next = state;
    }

    return 1;
}

static int parser_parse_rules(Parser *parser, RuleDecl **out_head)
{
    RuleDecl *tail;

    if (!parser_expect(parser, TOK_RULES, "'rules'")) {
        return 0;
    }
    if (!parser_expect(parser, TOK_COLON, "':'")) {
        return 0;
    }
    if (!parser_expect(parser, TOK_NEWLINE, "newline")) {
        return 0;
    }
    if (!parser_expect(parser, TOK_INDENT, "indent")) {
        return 0;
    }

    while (parser_peek(parser)->kind != TOK_DEDENT && parser_peek(parser)->kind != TOK_EOF) {
        int cond_sym;
        int action_sym;
        RuleDecl *rule;

        if (!parser_expect(parser, TOK_ON, "'on'")) {
            return 0;
        }
        if (!parser_expect_paren(parser, &cond_sym)) {
            return 0;
        }
        if (!parser_expect(parser, TOK_COLON, "':'")) {
            return 0;
        }
        if (!parser_expect(parser, TOK_PERFORM_EXECUTE, "'_perform:execute_'")) {
            return 0;
        }
        if (!parser_expect_paren(parser, &action_sym)) {
            return 0;
        }
        if (!parser_expect(parser, TOK_NEWLINE, "newline")) {
            return 0;
        }

        rule = parser_new_rule(parser, cond_sym, action_sym);
        if (rule == (RuleDecl *)0) {
            return 0;
        }

        if (*out_head == (RuleDecl *)0) {
            *out_head = rule;
        } else {
            tail = *out_head;
            while (tail->next != (RuleDecl *)0) {
                tail = tail->next;
            }
            tail->next = rule;
        }
    }

    if (!parser_expect(parser, TOK_DEDENT, "dedent")) {
        return 0;
    }
    return 1;
}

static int parser_parse_profile(Parser *parser, ProfileDecl **out_head)
{
    int name_sym;
    int host_sym;
    ProfileDecl *profile;
    ProfileDecl *tail;

    if (!parser_expect(parser, TOK_PROFILE, "'profile'")) {
        return 0;
    }
    if (!parser_expect_paren(parser, &name_sym)) {
        return 0;
    }
    if (!parser_expect(parser, TOK_ON, "'on'")) {
        return 0;
    }
    if (!parser_expect_paren(parser, &host_sym)) {
        return 0;
    }
    if (!parser_expect(parser, TOK_COLON, "':'")) {
        return 0;
    }
    if (!parser_expect(parser, TOK_NEWLINE, "newline")) {
        return 0;
    }
    if (!parser_expect(parser, TOK_INDENT, "indent")) {
        return 0;
    }

    profile = parser_new_profile(parser, name_sym, host_sym);
    if (profile == (ProfileDecl *)0) {
        return 0;
    }

    while (parser_peek(parser)->kind != TOK_DEDENT && parser_peek(parser)->kind != TOK_EOF) {
        switch (parser_peek(parser)->kind) {
        case TOK_TARGET:
            parser_advance(parser);
            if (!parser_expect(parser, TOK_COLON, "':'")) {
                return 0;
            }
            if (!parser_expect_paren(parser, &profile->target_sym)) {
                return 0;
            }
            if (!parser_expect(parser, TOK_NEWLINE, "newline")) {
                return 0;
            }
            break;
        case TOK_IDENT:
            if (!parser_parse_module(parser, &profile->modules)) {
                return 0;
            }
            break;
        case TOK_STATE:
            if (!parser_parse_state(parser, &profile->states)) {
                return 0;
            }
            break;
        case TOK_RULES:
            if (!parser_parse_rules(parser, &profile->rules)) {
                return 0;
            }
            break;
        case TOK_NEWLINE:
            parser_advance(parser);
            break;
        default:
            sprintf(parser->error, "line %d: unexpected token %s inside profile",
                parser_peek(parser)->line,
                token_kind_name(parser_peek(parser)->kind));
            return 0;
        }
    }

    if (!parser_expect(parser, TOK_DEDENT, "dedent")) {
        return 0;
    }

    if (*out_head == (ProfileDecl *)0) {
        *out_head = profile;
    } else {
        tail = *out_head;
        while (tail->next != (ProfileDecl *)0) {
            tail = tail->next;
        }
        tail->next = profile;
    }

    return 1;
}

int parser_parse(Parser *parser, const TokenStream *tokens, Arena *arena, Symtab *symtab, Program *out_program)
{
    parser->tokens = tokens;
    parser->pos = 0;
    parser->arena = arena;
    parser->symtab = symtab;
    parser->error[0] = '\0';
    out_program->profiles = (ProfileDecl *)0;

    while (parser_peek(parser)->kind != TOK_EOF) {
        if (parser_peek(parser)->kind == TOK_NEWLINE) {
            parser_advance(parser);
            continue;
        }
        if (!parser_parse_profile(parser, &out_program->profiles)) {
            return 0;
        }
    }

    return 1;
}
