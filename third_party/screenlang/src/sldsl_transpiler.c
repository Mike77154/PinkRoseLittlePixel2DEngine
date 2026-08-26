#include "sldsl_internal.h"

static void emit_line_start(SlDslEmitFn emit, void *user, int depth)
{
    sldsl_emit_indent(emit, user, depth);
}

static void emit_tail_if_any(SlDslEmitFn emit, void *user, const char *tail)
{
    if (tail != 0 && tail[0] != '\0') {
        sldsl_emit(emit, user, " ");
        sldsl_emit(emit, user, tail);
    }
}

static void emit_colon_if_block(SlDslEmitFn emit, void *user, int has_block)
{
    if (has_block) sldsl_emit(emit, user, ":");
    sldsl_emit_lf(emit, user);
}

static void emit_screen_line(const SlDslAst *ast, int node_index, SlDslEmitFn emit, void *user)
{
    const SlDslNode *n;
    int ci;
    const SlDslClause *cl;
    n = &ast->nodes[node_index];
    emit_line_start(emit, user, n->depth - 1);
    sldsl_emit(emit, user, "screen ");
    sldsl_emit(emit, user, n->head);
    if (n->tail[0] != '\0') {
        sldsl_emit(emit, user, "(");
        sldsl_emit(emit, user, n->tail);
        sldsl_emit(emit, user, ")");
    }
    ci = n->first_clause;
    while (ci >= 0) {
        cl = &ast->clauses[ci];
        if (!sldsl_eq(cl->key, "params") && !sldsl_eq(cl->key, "tail")) {
            sldsl_emit(emit, user, " ");
            sldsl_emit(emit, user, cl->key);
            if (!sldsl_eq(cl->value, "1")) {
                sldsl_emit(emit, user, " ");
                sldsl_emit(emit, user, cl->value);
            }
        }
        ci = cl->next_clause;
    }
    emit_colon_if_block(emit, user, n->has_block);
}

static void emit_node_line(const SlDslAst *ast, int node_index, SlDslEmitFn emit, void *user)
{
    const SlDslNode *n;
    n = &ast->nodes[node_index];
    if (n->kind == SLDSL_NODE_ROOT) return;
    if (n->kind == SLDSL_NODE_SCREEN) {
        emit_screen_line(ast, node_index, emit, user);
        return;
    }
    emit_line_start(emit, user, n->depth - 1);
    if (n->kind == SLDSL_NODE_STYLE) {
        sldsl_emit(emit, user, "style ");
        sldsl_emit(emit, user, n->head);
        emit_tail_if_any(emit, user, n->tail);
        emit_colon_if_block(emit, user, n->has_block);
        return;
    }
    if (n->kind == SLDSL_NODE_PROP) {
        sldsl_emit(emit, user, n->head);
        emit_tail_if_any(emit, user, n->tail);
        emit_colon_if_block(emit, user, n->has_block);
        return;
    }
    if (n->kind == SLDSL_NODE_TRANSLATE) sldsl_emit(emit, user, "translate");
    else if (n->kind == SLDSL_NODE_IF) sldsl_emit(emit, user, "if");
    else if (n->kind == SLDSL_NODE_ELIF) sldsl_emit(emit, user, "elif");
    else if (n->kind == SLDSL_NODE_ELSE) sldsl_emit(emit, user, "else");
    else if (n->kind == SLDSL_NODE_SHOWIF) sldsl_emit(emit, user, "showif");
    else if (n->kind == SLDSL_NODE_FOR) sldsl_emit(emit, user, "for");
    else if (n->kind == SLDSL_NODE_ON) sldsl_emit(emit, user, "on");
    else if (n->kind == SLDSL_NODE_USE) sldsl_emit(emit, user, "use");
    else if (n->kind == SLDSL_NODE_TRANSCLUDE) sldsl_emit(emit, user, "transclude");
    else if (n->kind == SLDSL_NODE_DEFAULT) sldsl_emit(emit, user, "default");
    else if (n->kind == SLDSL_NODE_HAS) sldsl_emit(emit, user, "has");
    else if (n->kind == SLDSL_NODE_PYTHON) sldsl_emit(emit, user, "python");
    else sldsl_emit(emit, user, n->head);
    emit_tail_if_any(emit, user, n->tail);
    emit_colon_if_block(emit, user, n->has_block);
}

static void transpile_node(const SlDslAst *ast, int node_index, SlDslEmitFn emit, void *user)
{
    int ch;
    if (ast == 0 || node_index < 0 || node_index >= ast->node_count) return;
    emit_node_line(ast, node_index, emit, user);
    ch = ast->nodes[node_index].first_child;
    while (ch >= 0) {
        transpile_node(ast, ch, emit, user);
        ch = ast->nodes[ch].next_sibling;
    }
}

int sldsl_transpile_renpy(const SlDslAst *ast, SlDslEmitFn emit, void *user)
{
    int ch;
    if (ast == 0) return SLDSL_ERR;
    ch = ast->nodes[0].first_child;
    while (ch >= 0) {
        transpile_node(ast, ch, emit, user);
        ch = ast->nodes[ch].next_sibling;
    }
    return SLDSL_OK;
}
