#include <stdio.h>
#include "nakama_camera_dsl/nakama_camera_dsl.h"

typedef struct nkd_parser_s {
    nkd_program *program;
    int index;
} nkd_parser;

static nkd_token *nkd_p_peek(nkd_parser *ps)
{
    return &ps->program->tokens[ps->index];
}

static nkd_token *nkd_p_prev(nkd_parser *ps)
{
    return &ps->program->tokens[ps->index - 1];
}

static int nkd_p_match(nkd_parser *ps, int type)
{
    if (nkd_p_peek(ps)->type == type) {
        ps->index += 1;
        return 1;
    }
    return 0;
}

static int nkd_p_expect(nkd_parser *ps, int type, const char *what)
{
    char msg[120];
    if (nkd_p_match(ps, type)) {
        return 1;
    }
    sprintf(msg, "expected %s near line %%d", what);
    nkd_set_error(ps->program, msg, 0, nkd_p_peek(ps)->line);
    return 0;
}

static void nkd_p_skip_newlines(nkd_parser *ps)
{
    while (nkd_p_match(ps, NKD_T_NEWLINE)) {
    }
}

static int nkd_p_parse_scalar(nkd_parser *ps, nkd_fx *out_value)
{
    nkd_fx n;
    nkd_fx d;
    if (!nkd_p_expect(ps, NKD_T_NUMBER, "number")) {
        return 0;
    }
    n = nkd_p_prev(ps)->value;
    if (nkd_p_match(ps, NKD_T_SLASH)) {
        if (!nkd_p_expect(ps, NKD_T_NUMBER, "number after '/'")) {
            return 0;
        }
        d = nkd_p_prev(ps)->value;
        if (d == 0) {
            nkd_set_error(ps->program, "division by zero near line %d", 0, nkd_p_prev(ps)->line);
            return 0;
        }
        *out_value = nkd_fx_ratio(n, d);
        return 1;
    }
    *out_value = n;
    return 1;
}

static int nkd_p_parse_int(nkd_parser *ps, int *out_value)
{
    nkd_fx value;
    if (!nkd_p_parse_scalar(ps, &value)) {
        return 0;
    }
    *out_value = (int) nkd_fx_to_int(value);
    return 1;
}

static int nkd_p_parse_name(nkd_parser *ps, char *out_name)
{
    if (!nkd_p_expect(ps, NKD_T_IDENT, "identifier")) {
        return 0;
    }
    nkd_text_copy(out_name, NKD_MAX_IDENT + 1, nkd_p_prev(ps)->text);
    return 1;
}

static int nkd_p_finish_triple(nkd_parser *ps, nkd_ast_node *n)
{
    if (!nkd_p_parse_scalar(ps, &n->fx[0])) {
        return 0;
    }
    if (!nkd_p_parse_scalar(ps, &n->fx[1])) {
        return 0;
    }
    if (!nkd_p_parse_scalar(ps, &n->fx[2])) {
        return 0;
    }
    return 1;
}

static int nkd_p_parse_mode_payload(nkd_parser *ps, nkd_ast_node *n, int mode_token)
{
    if (mode_token == NKD_T_KW_PERSPECTIVE) {
        nkd_text_copy(n->text, NKD_MAX_IDENT + 1, "perspective");
        n->iv[0] = NKD_MODE_PERSPECTIVE;
        if (!nkd_p_parse_scalar(ps, &n->fx[0])) return 0;
        if (!nkd_p_parse_scalar(ps, &n->fx[1])) return 0;
        if (!nkd_p_parse_scalar(ps, &n->fx[2])) return 0;
        return 1;
    }
    if (mode_token == NKD_T_KW_ORTHO) {
        nkd_text_copy(n->text, NKD_MAX_IDENT + 1, "ortho");
        n->iv[0] = NKD_MODE_ORTHO;
        if (!nkd_p_parse_scalar(ps, &n->fx[0])) return 0;
        if (!nkd_p_parse_scalar(ps, &n->fx[1])) return 0;
        if (!nkd_p_parse_scalar(ps, &n->fx[2])) return 0;
        return 1;
    }
    if (mode_token == NKD_T_KW_ORBIT) {
        nkd_text_copy(n->text, NKD_MAX_IDENT + 1, "orbit");
        n->iv[0] = NKD_MODE_ORBIT;
        if (!nkd_p_parse_scalar(ps, &n->fx[0])) return 0;
        if (!nkd_p_parse_scalar(ps, &n->fx[1])) return 0;
        if (!nkd_p_parse_scalar(ps, &n->fx[2])) return 0;
        if (!nkd_p_parse_scalar(ps, &n->fx[3])) return 0;
        if (!nkd_p_parse_scalar(ps, &n->fx[4])) return 0;
        if (!nkd_p_parse_scalar(ps, &n->fx[5])) return 0;
        return 1;
    }
    nkd_set_error(ps->program, "expected camera mode near line %d", 0, nkd_p_peek(ps)->line);
    return 0;
}

static int nkd_p_parse_statement(nkd_parser *ps, int block_node);

static int nkd_p_block_close_kind(nkd_parser *ps)
{
    if (nkd_p_match(ps, NKD_T_LBRACE)) {
        return NKD_T_RBRACE;
    }
    if (nkd_p_match(ps, NKD_T_COLON)) {
        return NKD_T_KW_END;
    }
    return NKD_T_KW_END;
}

static int nkd_p_close_block(nkd_parser *ps, int close_kind)
{
    if (close_kind == NKD_T_RBRACE) {
        return nkd_p_expect(ps, NKD_T_RBRACE, "'}'");
    }
    return nkd_p_expect(ps, NKD_T_KW_END, "end");
}

static int nkd_p_parse_block_body(nkd_parser *ps, int block_node, int close_kind)
{
    nkd_p_skip_newlines(ps);
    while (nkd_p_peek(ps)->type != close_kind && nkd_p_peek(ps)->type != NKD_T_EOF) {
        if (!nkd_p_parse_statement(ps, block_node)) {
            return 0;
        }
        nkd_p_skip_newlines(ps);
    }
    return nkd_p_close_block(ps, close_kind);
}

static int nkd_p_parse_repeat(nkd_parser *ps, int block_node, int line)
{
    int node;
    int close_kind;
    nkd_fx count_fx;
    int count;
    nkd_ast_node *n;

    node = nkd_ast_new(ps->program, NKD_AST_REPEAT, line);
    if (node < 0) {
        return 0;
    }
    n = &ps->program->ast[node];
    if (!nkd_p_parse_scalar(ps, &count_fx)) {
        return 0;
    }
    count = (int) nkd_fx_to_int(count_fx);
    if (count < 0) {
        count = 0;
    }
    n->iv[0] = count;
    nkd_text_copy(n->text, NKD_MAX_IDENT + 1, "repeat");
    close_kind = nkd_p_block_close_kind(ps);
    if (!nkd_p_parse_block_body(ps, node, close_kind)) {
        return 0;
    }
    nkd_ast_add_child(ps->program, block_node, node);
    return 1;
}

static int nkd_p_parse_camera_command(nkd_parser *ps, int block_node, int line)
{
    int node;
    int mode_token;
    nkd_ast_node *n;

    node = nkd_ast_new(ps->program, NKD_AST_CAMERA, line);
    if (node < 0) {
        return 0;
    }
    n = &ps->program->ast[node];
    if (!nkd_p_parse_name(ps, n->name)) {
        return 0;
    }

    mode_token = nkd_p_peek(ps)->type;
    if (nkd_registry_mode_from_token(mode_token) != NKD_MODE_NONE) {
        ps->index += 1;
        n->type = NKD_AST_CAMERA_MODE;
        if (!nkd_p_parse_mode_payload(ps, n, mode_token)) {
            return 0;
        }
    }
    nkd_ast_add_child(ps->program, block_node, node);
    return 1;
}

static int nkd_p_parse_mode_command(nkd_parser *ps, int block_node, int line, int mode_token)
{
    int node;
    nkd_ast_node *n;
    node = nkd_ast_new(ps->program, NKD_AST_CAMERA_MODE, line);
    if (node < 0) {
        return 0;
    }
    n = &ps->program->ast[node];
    if (!nkd_p_parse_name(ps, n->name)) {
        return 0;
    }
    if (!nkd_p_parse_mode_payload(ps, n, mode_token)) {
        return 0;
    }
    nkd_ast_add_child(ps->program, block_node, node);
    return 1;
}

static int nkd_p_parse_axis_command(nkd_parser *ps, int block_node, int line, int token_type)
{
    int node;
    nkd_ast_node *n;
    node = nkd_ast_new(ps->program, NKD_AST_TURN, line);
    if (node < 0) {
        return 0;
    }
    n = &ps->program->ast[node];
    if (!nkd_p_parse_name(ps, n->name)) {
        return 0;
    }
    if (token_type == NKD_T_KW_PITCH) {
        if (!nkd_p_parse_scalar(ps, &n->fx[0])) return 0;
    } else if (token_type == NKD_T_KW_YAW) {
        if (!nkd_p_parse_scalar(ps, &n->fx[1])) return 0;
    } else {
        if (!nkd_p_parse_scalar(ps, &n->fx[2])) return 0;
    }
    nkd_ast_add_child(ps->program, block_node, node);
    return 1;
}

static int nkd_p_parse_statement(nkd_parser *ps, int block_node)
{
    nkd_program *p;
    nkd_ast_node *n;
    int node;
    int t;
    int line;

    p = ps->program;
    t = nkd_p_peek(ps)->type;
    if (t == NKD_T_NEWLINE) {
        ps->index += 1;
        return 1;
    }
    if (t == NKD_T_RBRACE || t == NKD_T_KW_END || t == NKD_T_EOF) {
        return 1;
    }

    ps->index += 1;
    line = nkd_p_prev(ps)->line;

    if (t == NKD_T_KW_REPEAT) {
        return nkd_p_parse_repeat(ps, block_node, line);
    }
    if (t == NKD_T_KW_CAMERA) {
        return nkd_p_parse_camera_command(ps, block_node, line);
    }
    if (t == NKD_T_KW_PERSPECTIVE || t == NKD_T_KW_ORTHO || t == NKD_T_KW_ORBIT) {
        return nkd_p_parse_mode_command(ps, block_node, line, t);
    }
    if (t == NKD_T_KW_YAW || t == NKD_T_KW_PITCH || t == NKD_T_KW_ROLL) {
        return nkd_p_parse_axis_command(ps, block_node, line, t);
    }

    node = nkd_ast_new(p, NKD_AST_BLOCK, line);
    if (node < 0) {
        return 0;
    }
    n = &p->ast[node];

    switch (t) {
        case NKD_T_KW_USE:
            n->type = NKD_AST_USE_CAMERA;
            if (!nkd_p_parse_name(ps, n->name)) return 0;
            break;
        case NKD_T_KW_VIEWPORT:
            n->type = NKD_AST_VIEWPORT;
            if (!nkd_p_parse_int(ps, &n->iv[0])) return 0;
            if (!nkd_p_parse_int(ps, &n->iv[1])) return 0;
            break;
        case NKD_T_KW_POS:
        case NKD_T_KW_POSITION:
            n->type = NKD_AST_SET_POSITION;
            if (!nkd_p_parse_name(ps, n->name)) return 0;
            if (!nkd_p_finish_triple(ps, n)) return 0;
            break;
        case NKD_T_KW_MOVE:
            n->type = NKD_AST_MOVE;
            if (!nkd_p_parse_name(ps, n->name)) return 0;
            if (!nkd_p_finish_triple(ps, n)) return 0;
            break;
        case NKD_T_KW_TARGET:
        case NKD_T_KW_LOOKAT:
            n->type = NKD_AST_SET_TARGET;
            if (!nkd_p_parse_name(ps, n->name)) return 0;
            if (!nkd_p_finish_triple(ps, n)) return 0;
            break;
        case NKD_T_KW_ROT:
        case NKD_T_KW_ROTATION:
            n->type = NKD_AST_SET_ROTATION;
            if (!nkd_p_parse_name(ps, n->name)) return 0;
            if (!nkd_p_finish_triple(ps, n)) return 0;
            break;
        case NKD_T_KW_TURN:
            n->type = NKD_AST_TURN;
            if (!nkd_p_parse_name(ps, n->name)) return 0;
            if (!nkd_p_finish_triple(ps, n)) return 0;
            break;
        case NKD_T_KW_ZOOM:
            n->type = NKD_AST_ZOOM;
            if (!nkd_p_parse_name(ps, n->name)) return 0;
            if (!nkd_p_parse_scalar(ps, &n->fx[0])) return 0;
            break;
        case NKD_T_KW_LET:
            n->type = NKD_AST_LET;
            if (!nkd_p_parse_name(ps, n->name)) return 0;
            if (!nkd_p_parse_scalar(ps, &n->fx[0])) return 0;
            break;
        case NKD_T_KW_SET:
            n->type = NKD_AST_SET;
            if (!nkd_p_parse_name(ps, n->name)) return 0;
            if (!nkd_p_parse_scalar(ps, &n->fx[0])) return 0;
            break;
        case NKD_T_KW_ADD:
            n->type = NKD_AST_ADD;
            if (!nkd_p_parse_name(ps, n->name)) return 0;
            if (!nkd_p_parse_scalar(ps, &n->fx[0])) return 0;
            break;
        case NKD_T_KW_PRINT:
            n->type = NKD_AST_PRINT;
            if (nkd_p_peek(ps)->type == NKD_T_IDENT) {
                n->iv[0] = 1;
                if (!nkd_p_parse_name(ps, n->name)) return 0;
            } else {
                n->iv[0] = 0;
                if (!nkd_p_parse_scalar(ps, &n->fx[0])) return 0;
            }
            break;
        default:
            nkd_set_error(p, "unexpected token near line %d", 0, line);
            return 0;
    }

    nkd_ast_add_child(p, block_node, node);
    return 1;
}

static int nkd_p_parse_named_block(nkd_parser *ps, int token_type, int *out_root)
{
    int root;
    int close_kind;
    const char *name;

    name = token_type == NKD_T_KW_SCENE ? "scene" : "tick";
    if (!nkd_p_expect(ps, token_type, name)) {
        return 0;
    }
    root = nkd_ast_new(ps->program, NKD_AST_BLOCK, nkd_p_prev(ps)->line);
    if (root < 0) {
        return 0;
    }
    nkd_text_copy(ps->program->ast[root].text, NKD_MAX_IDENT + 1, name);
    close_kind = nkd_p_block_close_kind(ps);
    if (!nkd_p_parse_block_body(ps, root, close_kind)) {
        return 0;
    }
    *out_root = root;
    return 1;
}

int nkd_parse(nkd_program *p)
{
    nkd_parser ps;
    int implicit_scene;

    if (p == 0) {
        return 0;
    }
    nkd_ast_reset(p);
    p->error[0] = '\0';
    ps.program = p;
    ps.index = 0;
    implicit_scene = -1;

    nkd_p_skip_newlines(&ps);
    while (nkd_p_peek(&ps)->type != NKD_T_EOF) {
        if (nkd_p_peek(&ps)->type == NKD_T_KW_SCENE) {
            if (p->root_scene >= 0) {
                nkd_set_error(p, "duplicate scene block near line %d", 0, nkd_p_peek(&ps)->line);
                return 0;
            }
            if (!nkd_p_parse_named_block(&ps, NKD_T_KW_SCENE, &p->root_scene)) {
                return 0;
            }
        } else if (nkd_p_peek(&ps)->type == NKD_T_KW_TICK) {
            if (p->root_tick >= 0) {
                nkd_set_error(p, "duplicate tick block near line %d", 0, nkd_p_peek(&ps)->line);
                return 0;
            }
            if (!nkd_p_parse_named_block(&ps, NKD_T_KW_TICK, &p->root_tick)) {
                return 0;
            }
        } else {
            if (implicit_scene < 0) {
                implicit_scene = nkd_ast_new(p, NKD_AST_BLOCK, nkd_p_peek(&ps)->line);
                if (implicit_scene < 0) {
                    return 0;
                }
                nkd_text_copy(p->ast[implicit_scene].text, NKD_MAX_IDENT + 1, "scene");
                p->root_scene = implicit_scene;
            }
            if (!nkd_p_parse_statement(&ps, implicit_scene)) {
                return 0;
            }
        }
        nkd_p_skip_newlines(&ps);
    }
    return 1;
}
