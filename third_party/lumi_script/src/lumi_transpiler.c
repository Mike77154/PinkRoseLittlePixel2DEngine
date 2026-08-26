#include "lumi_transpiler.h"

static int emit_stmt(const lumi_ast* ast, lumi_id stmt, lumi_emit_fn emit, void* user, lumi_u16 depth);

static int emit_list(const lumi_ast* ast, lumi_id list, lumi_emit_fn emit, void* user, lumi_u16 depth)
{
    lumi_id li;
    int rc;
    li = list;
    while (li != LUMI_ID_NONE) {
        rc = emit_stmt(ast, ast->lists[li].item, emit, user, depth);
        if (rc != LUMI_OK) return rc;
        li = ast->lists[li].next;
    }
    return LUMI_OK;
}

static int emit_args(const lumi_ast* ast, lumi_id list, lumi_emit_fn emit, void* user)
{
    lumi_id li;
    int rc;
    li = list;
    while (li != LUMI_ID_NONE) {
        const lumi_node* an;
        an = &ast->nodes[ast->lists[li].item];
        if (an->kind == LUMI_NODE_ARG) {
            rc = lumi_emit_cstr(emit, user, " "); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_slice(emit, user, an->as.arg.text); if (rc != LUMI_OK) return rc;
        }
        li = ast->lists[li].next;
    }
    return LUMI_OK;
}

static int emit_body(const lumi_ast* ast, lumi_id list, lumi_emit_fn emit, void* user, lumi_u16 depth)
{
    int rc;
    rc = lumi_emit_indent(emit, user, depth); if (rc != LUMI_OK) return rc;
    rc = lumi_emit_cstr(emit, user, "begin"); if (rc != LUMI_OK) return rc;
    rc = lumi_emit_nl(emit, user); if (rc != LUMI_OK) return rc;
    rc = emit_list(ast, list, emit, user, (lumi_u16)(depth + 1u)); if (rc != LUMI_OK) return rc;
    rc = lumi_emit_indent(emit, user, depth); if (rc != LUMI_OK) return rc;
    rc = lumi_emit_cstr(emit, user, "end"); if (rc != LUMI_OK) return rc;
    return lumi_emit_nl(emit, user);
}

static int emit_stmt(const lumi_ast* ast, lumi_id stmt, lumi_emit_fn emit, void* user, lumi_u16 depth)
{
    const lumi_node* n;
    int rc;
    if (stmt == LUMI_ID_NONE) return LUMI_OK;
    n = &ast->nodes[stmt];
    rc = lumi_emit_indent(emit, user, depth); if (rc != LUMI_OK) return rc;
    switch (n->kind) {
        case LUMI_NODE_STMT_CMD:
            rc = lumi_emit_slice(emit, user, n->as.cmd.verb); if (rc != LUMI_OK) return rc;
            rc = emit_args(ast, n->as.cmd.args, emit, user); if (rc != LUMI_OK) return rc;
            if (n->as.cmd.action != LUMI_ID_NONE) {
                rc = lumi_emit_cstr(emit, user, " -> "); if (rc != LUMI_OK) return rc;
                return emit_stmt(ast, n->as.cmd.action, emit, user, 0u);
            }
            return lumi_emit_nl(emit, user);
        case LUMI_NODE_STMT_GO:
            rc = lumi_emit_cstr(emit, user, "go "); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_slice(emit, user, n->as.go_.target); if (rc != LUMI_OK) return rc;
            return lumi_emit_nl(emit, user);
        case LUMI_NODE_STMT_WAIT: {
            char buf[24];
            lumi_u32_to_cstr(n->as.wait_.ms, buf, (lumi_u16)sizeof(buf));
            rc = lumi_emit_cstr(emit, user, "wait "); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_cstr(emit, user, buf); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_cstr(emit, user, " ms"); if (rc != LUMI_OK) return rc;
            return lumi_emit_nl(emit, user);
        }
        case LUMI_NODE_STMT_RESTART:
            rc = lumi_emit_cstr(emit, user, "restart"); if (rc != LUMI_OK) return rc;
            return lumi_emit_nl(emit, user);
        case LUMI_NODE_STMT_NOTE:
            rc = lumi_emit_cstr(emit, user, "note "); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_slice(emit, user, n->as.note_.text); if (rc != LUMI_OK) return rc;
            return lumi_emit_nl(emit, user);
        case LUMI_NODE_STMT_SET:
            if (n->as.set_.mode == (lumi_u8)LUMI_SET_DECLARE) rc = lumi_emit_cstr(emit, user, "let ");
            else rc = lumi_emit_cstr(emit, user, "set ");
            if (rc != LUMI_OK) return rc;
            rc = lumi_emit_slice(emit, user, n->as.set_.name); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_cstr(emit, user, " = "); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_slice(emit, user, n->as.set_.value); if (rc != LUMI_OK) return rc;
            return lumi_emit_nl(emit, user);
        case LUMI_NODE_STMT_CALL:
            rc = lumi_emit_cstr(emit, user, "call "); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_slice(emit, user, n->as.call_.target); if (rc != LUMI_OK) return rc;
            rc = emit_args(ast, n->as.call_.args, emit, user); if (rc != LUMI_OK) return rc;
            return lumi_emit_nl(emit, user);
        case LUMI_NODE_STMT_RETURN:
            rc = lumi_emit_cstr(emit, user, "return "); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_slice(emit, user, n->as.return_.value); if (rc != LUMI_OK) return rc;
            return lumi_emit_nl(emit, user);
        case LUMI_NODE_STMT_EMIT:
            rc = lumi_emit_cstr(emit, user, "emit "); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_slice(emit, user, n->as.emit_.event_name); if (rc != LUMI_OK) return rc;
            rc = emit_args(ast, n->as.emit_.args, emit, user); if (rc != LUMI_OK) return rc;
            return lumi_emit_nl(emit, user);
        case LUMI_NODE_STMT_IF:
            rc = lumi_emit_cstr(emit, user, "if "); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_slice(emit, user, n->as.if_.cond); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_nl(emit, user); if (rc != LUMI_OK) return rc;
            rc = emit_body(ast, n->as.if_.then_body, emit, user, depth); if (rc != LUMI_OK) return rc;
            if (n->as.if_.else_body != LUMI_ID_NONE) {
                rc = lumi_emit_indent(emit, user, depth); if (rc != LUMI_OK) return rc;
                rc = lumi_emit_cstr(emit, user, "else"); if (rc != LUMI_OK) return rc;
                rc = lumi_emit_nl(emit, user); if (rc != LUMI_OK) return rc;
                rc = emit_body(ast, n->as.if_.else_body, emit, user, depth); if (rc != LUMI_OK) return rc;
            }
            return LUMI_OK;
        case LUMI_NODE_STMT_WHILE:
            rc = lumi_emit_cstr(emit, user, "while "); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_slice(emit, user, n->as.while_.cond); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_nl(emit, user); if (rc != LUMI_OK) return rc;
            return emit_body(ast, n->as.while_.body, emit, user, depth);
        case LUMI_NODE_STMT_REPEAT: {
            char buf[24];
            rc = lumi_emit_cstr(emit, user, "repeat "); if (rc != LUMI_OK) return rc;
            if (n->as.repeat_.mode == (lumi_u8)LUMI_REPEAT_FOREVER) rc = lumi_emit_cstr(emit, user, "forever");
            else {
                lumi_u32_to_cstr(n->as.repeat_.count, buf, (lumi_u16)sizeof(buf));
                rc = lumi_emit_cstr(emit, user, buf); if (rc != LUMI_OK) return rc;
                rc = lumi_emit_cstr(emit, user, " times");
            }
            if (rc != LUMI_OK) return rc;
            rc = lumi_emit_nl(emit, user); if (rc != LUMI_OK) return rc;
            return emit_body(ast, n->as.repeat_.body, emit, user, depth);
        }
        default:
            rc = lumi_emit_cstr(emit, user, "note <unknown-stmt>"); if (rc != LUMI_OK) return rc;
            return lumi_emit_nl(emit, user);
    }
}

static int emit_canon_ast(const lumi_ast* ast, lumi_emit_fn emit, void* user)
{
    const lumi_node* root;
    lumi_id li;
    int rc;
    if (!lumi_slice_is_empty(ast->app_name)) {
        rc = lumi_emit_cstr(emit, user, "app "); if (rc != LUMI_OK) return rc;
        rc = lumi_emit_slice(emit, user, ast->app_name); if (rc != LUMI_OK) return rc;
        rc = lumi_emit_nl(emit, user); if (rc != LUMI_OK) return rc;
        rc = lumi_emit_nl(emit, user); if (rc != LUMI_OK) return rc;
    }
    if (ast->root == LUMI_ID_NONE) return LUMI_OK;
    root = &ast->nodes[ast->root];
    li = root->as.program.items;
    while (li != LUMI_ID_NONE) {
        const lumi_node* n;
        n = &ast->nodes[ast->lists[li].item];
        if (n->kind == LUMI_NODE_BLOCK) {
            rc = lumi_emit_cstr(emit, user, lumi_block_kind_name(n->as.block.block_kind)); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_cstr(emit, user, " "); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_slice(emit, user, n->as.block.name); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_nl(emit, user); if (rc != LUMI_OK) return rc;
            rc = emit_body(ast, n->as.block.body, emit, user, 0u); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_nl(emit, user); if (rc != LUMI_OK) return rc;
        } else if (n->kind == LUMI_NODE_EVENT) {
            rc = lumi_emit_cstr(emit, user, "when "); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_slice(emit, user, n->as.event.spec); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_nl(emit, user); if (rc != LUMI_OK) return rc;
            rc = emit_body(ast, n->as.event.body, emit, user, 0u); if (rc != LUMI_OK) return rc;
            rc = lumi_emit_nl(emit, user); if (rc != LUMI_OK) return rc;
        }
        li = ast->lists[li].next;
    }
    return LUMI_OK;
}

static int emit_ir(const lumi_program* program, lumi_emit_fn emit, void* user)
{
    lumi_u16 i;
    int rc;
    char buf[24];
    for (i = 0u; i < program->ir.len; i = (lumi_u16)(i + 1u)) {
        lumi_u32_to_cstr((lumi_u32)i, buf, (lumi_u16)sizeof(buf));
        rc = lumi_emit_cstr(emit, user, buf); if (rc != LUMI_OK) return rc;
        rc = lumi_emit_cstr(emit, user, ": "); if (rc != LUMI_OK) return rc;
        rc = lumi_emit_cstr(emit, user, lumi_ir_op_name(program->ir.code[i].op)); if (rc != LUMI_OK) return rc;
        rc = lumi_emit_cstr(emit, user, " "); if (rc != LUMI_OK) return rc;
        rc = lumi_emit_slice(emit, user, program->ir.code[i].text); if (rc != LUMI_OK) return rc;
        rc = lumi_emit_nl(emit, user); if (rc != LUMI_OK) return rc;
    }
    return LUMI_OK;
}

static int emit_bytecode(const lumi_program* program, lumi_emit_fn emit, void* user)
{
    lumi_u16 i;
    int rc;
    char buf[24];
    for (i = 0u; i < program->bytecode.len; i = (lumi_u16)(i + 1u)) {
        lumi_u32_to_cstr((lumi_u32)i, buf, (lumi_u16)sizeof(buf));
        rc = lumi_emit_cstr(emit, user, buf); if (rc != LUMI_OK) return rc;
        rc = lumi_emit_cstr(emit, user, ": "); if (rc != LUMI_OK) return rc;
        rc = lumi_emit_cstr(emit, user, lumi_opcode_name(program->bytecode.code[i].op)); if (rc != LUMI_OK) return rc;
        rc = lumi_emit_cstr(emit, user, " "); if (rc != LUMI_OK) return rc;
        rc = lumi_emit_slice(emit, user, program->bytecode.code[i].text); if (rc != LUMI_OK) return rc;
        rc = lumi_emit_nl(emit, user); if (rc != LUMI_OK) return rc;
    }
    return LUMI_OK;
}

int lumi_transpile_ast(const lumi_ast* ast, lumi_u8 target, lumi_emit_fn emit, void* user)
{
    int rc;
    if (ast == 0 || emit == 0) return LUMI_ERR_BAD_ARG;
    if (target == (lumi_u8)LUMI_TARGET_LUA) {
        rc = lumi_emit_cstr(emit, user, "-- Lumi canonical source rendered for Lua host\n"); if (rc != LUMI_OK) return rc;
    } else if (target == (lumi_u8)LUMI_TARGET_PY) {
        rc = lumi_emit_cstr(emit, user, "# Lumi canonical source rendered for Python host\n"); if (rc != LUMI_OK) return rc;
    } else if (target == (lumi_u8)LUMI_TARGET_JS) {
        rc = lumi_emit_cstr(emit, user, "// Lumi canonical source rendered for JS host\n"); if (rc != LUMI_OK) return rc;
    }
    return emit_canon_ast(ast, emit, user);
}

int lumi_transpile_program(const lumi_program* program, lumi_u8 target, lumi_emit_fn emit, void* user)
{
    if (program == 0 || emit == 0) return LUMI_ERR_BAD_ARG;
    if (target == (lumi_u8)LUMI_TARGET_IR) return emit_ir(program, emit, user);
    if (target == (lumi_u8)LUMI_TARGET_BYTECODE) return emit_bytecode(program, emit, user);
    return lumi_transpile_ast(&program->ast, target, emit, user);
}

lumi_u8 lumi_transpile_target_from_cstr(const char* name)
{
    lumi_slice s;
    s = lumi_slice_from_cstr(name);
    if (lumi_slice_eq_cstr(s, "lua")) return (lumi_u8)LUMI_TARGET_LUA;
    if (lumi_slice_eq_cstr(s, "py")) return (lumi_u8)LUMI_TARGET_PY;
    if (lumi_slice_eq_cstr(s, "python")) return (lumi_u8)LUMI_TARGET_PY;
    if (lumi_slice_eq_cstr(s, "js")) return (lumi_u8)LUMI_TARGET_JS;
    if (lumi_slice_eq_cstr(s, "javascript")) return (lumi_u8)LUMI_TARGET_JS;
    if (lumi_slice_eq_cstr(s, "ir")) return (lumi_u8)LUMI_TARGET_IR;
    if (lumi_slice_eq_cstr(s, "bytecode")) return (lumi_u8)LUMI_TARGET_BYTECODE;
    return (lumi_u8)LUMI_TARGET_CANON;
}
