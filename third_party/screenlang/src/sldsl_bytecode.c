#include "sldsl_internal.h"

static int compile_node(const SlDslAst *ast, SlDslProgram *program, int node_index);

static int emit_clauses(const SlDslAst *ast, SlDslProgram *program, int node_index)
{
    int ci;
    int rc;
    ci = ast->nodes[node_index].first_clause;
    while (ci >= 0) {
        rc = sldsl_program_emit(program, SLDSL_OP_PROP_SET, ci, ast->clauses[ci].node_index, 0);
        if (rc < 0) return rc;
        if (sldsl_is_action_property(ast->clauses[ci].key)) {
            rc = sldsl_program_emit(program, SLDSL_OP_ACTION, ci, ast->clauses[ci].node_index, 0);
            if (rc < 0) return rc;
        }
        ci = ast->clauses[ci].next_clause;
    }
    return SLDSL_OK;
}

static int compile_children(const SlDslAst *ast, SlDslProgram *program, int node_index)
{
    int ch;
    int rc;
    ch = ast->nodes[node_index].first_child;
    while (ch >= 0) {
        rc = compile_node(ast, program, ch);
        if (rc < 0) return rc;
        ch = ast->nodes[ch].next_sibling;
    }
    return SLDSL_OK;
}

static int compile_generic_node(const SlDslAst *ast, SlDslProgram *program, int node_index)
{
    int rc;
    const SlDslNode *n;
    n = &ast->nodes[node_index];
    rc = sldsl_program_emit(program, SLDSL_OP_NODE_BEGIN, node_index, n->kind, n->depth);
    if (rc < 0) return rc;
    rc = emit_clauses(ast, program, node_index);
    if (rc < 0) return rc;
    rc = compile_children(ast, program, node_index);
    if (rc < 0) return rc;
    return sldsl_program_emit(program, SLDSL_OP_NODE_END, node_index, n->kind, n->depth);
}

static int compile_node(const SlDslAst *ast, SlDslProgram *program, int node_index)
{
    int rc;
    const SlDslNode *n;
    int begin_op;
    int end_op;
    if (ast == 0 || program == 0 || node_index < 0 || node_index >= ast->node_count) return SLDSL_ERR;
    n = &ast->nodes[node_index];
    if (n->kind == SLDSL_NODE_SCREEN) {
        rc = sldsl_program_emit(program, SLDSL_OP_SCREEN_BEGIN, node_index, n->kind, n->depth);
        if (rc < 0) return rc;
        rc = emit_clauses(ast, program, node_index);
        if (rc < 0) return rc;
        rc = compile_children(ast, program, node_index);
        if (rc < 0) return rc;
        return sldsl_program_emit(program, SLDSL_OP_SCREEN_END, node_index, n->kind, n->depth);
    }
    if (n->kind == SLDSL_NODE_STMT || n->kind == SLDSL_NODE_HAS) {
        rc = sldsl_program_emit(program, SLDSL_OP_DISPLAYABLE_BEGIN, node_index, n->kind, n->depth);
        if (rc < 0) return rc;
        rc = emit_clauses(ast, program, node_index);
        if (rc < 0) return rc;
        rc = compile_children(ast, program, node_index);
        if (rc < 0) return rc;
        return sldsl_program_emit(program, SLDSL_OP_DISPLAYABLE_END, node_index, n->kind, n->depth);
    }
    if (n->kind == SLDSL_NODE_DEFAULT) return sldsl_program_emit(program, SLDSL_OP_DEFAULT, node_index, n->kind, n->depth);
    if (n->kind == SLDSL_NODE_USE) {
        rc = sldsl_program_emit(program, SLDSL_OP_USE, node_index, n->kind, n->depth);
        if (rc < 0) return rc;
        rc = emit_clauses(ast, program, node_index);
        if (rc < 0) return rc;
        return compile_children(ast, program, node_index);
    }
    begin_op = 0;
    end_op = 0;
    if (n->kind == SLDSL_NODE_IF) { begin_op = SLDSL_OP_IF_BEGIN; end_op = SLDSL_OP_IF_END; }
    else if (n->kind == SLDSL_NODE_ELIF) { begin_op = SLDSL_OP_ELIF_BEGIN; end_op = SLDSL_OP_ELIF_END; }
    else if (n->kind == SLDSL_NODE_ELSE) { begin_op = SLDSL_OP_ELSE_BEGIN; end_op = SLDSL_OP_ELSE_END; }
    else if (n->kind == SLDSL_NODE_SHOWIF) { begin_op = SLDSL_OP_SHOWIF_BEGIN; end_op = SLDSL_OP_SHOWIF_END; }
    else if (n->kind == SLDSL_NODE_FOR) { begin_op = SLDSL_OP_FOR_BEGIN; end_op = SLDSL_OP_FOR_END; }
    if (begin_op != 0) {
        rc = sldsl_program_emit(program, begin_op, node_index, n->kind, n->depth);
        if (rc < 0) return rc;
        rc = compile_children(ast, program, node_index);
        if (rc < 0) return rc;
        return sldsl_program_emit(program, end_op, node_index, n->kind, n->depth);
    }
    return compile_generic_node(ast, program, node_index);
}

int sldsl_bytecode_compile_ast(const SlDslAst *ast, SlDslProgram *program)
{
    int rc;
    if (ast == 0 || program == 0) return SLDSL_ERR;
    sldsl_program_init(program);
    rc = compile_node(ast, program, 0);
    if (rc < 0) return rc;
    return sldsl_program_emit(program, SLDSL_OP_HALT, 0, 0, 0) < 0 ? SLDSL_ERR_CAPACITY : SLDSL_OK;
}
