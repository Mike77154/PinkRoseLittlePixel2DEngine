#include "lumi_bytecode.h"

void lumi_bytecode_init(lumi_bytecode* bc,
                        lumi_bc_instr* code,
                        lumi_u16 code_cap,
                        lumi_value* consts,
                        lumi_u16 consts_cap)
{
    bc->code = code;
    bc->cap = code_cap;
    bc->consts = consts;
    bc->consts_cap = consts_cap;
    lumi_bytecode_reset(bc);
}

void lumi_bytecode_reset(lumi_bytecode* bc)
{
    if (bc == 0) return;
    bc->len = 0u;
    bc->consts_len = 0u;
}

int lumi_bytecode_emit(lumi_bytecode* bc, lumi_u8 op, lumi_id node, lumi_slice text, lumi_u32 x, lumi_u32 y, lumi_u16* out_pc)
{
    lumi_u16 pc;
    if (bc == 0 || bc->code == 0) return LUMI_ERR_BAD_ARG;
    if (bc->len >= bc->cap) return LUMI_ERR_OOM;
    pc = bc->len;
    bc->code[pc].op = op;
    bc->code[pc].flags = 0u;
    bc->code[pc].a = 0u;
    bc->code[pc].x = x;
    bc->code[pc].y = y;
    bc->code[pc].node = node;
    bc->code[pc].text = text;
    bc->len = (lumi_u16)(bc->len + 1u);
    if (out_pc != 0) *out_pc = pc;
    return LUMI_OK;
}

int lumi_bytecode_patch_x(lumi_bytecode* bc, lumi_u16 pc, lumi_u32 x)
{
    if (bc == 0 || pc >= bc->len) return LUMI_ERR_RANGE;
    bc->code[pc].x = x;
    return LUMI_OK;
}

int lumi_bytecode_patch_y(lumi_bytecode* bc, lumi_u16 pc, lumi_u32 y)
{
    if (bc == 0 || pc >= bc->len) return LUMI_ERR_RANGE;
    bc->code[pc].y = y;
    return LUMI_OK;
}

static int compile_stmt(lumi_bytecode* bc, const lumi_ast* ast, lumi_symtab* symtab, lumi_id stmt);

static int compile_list(lumi_bytecode* bc, const lumi_ast* ast, lumi_symtab* symtab, lumi_id list)
{
    lumi_id li;
    int rc;
    li = list;
    while (li != LUMI_ID_NONE) {
        rc = compile_stmt(bc, ast, symtab, ast->lists[li].item);
        if (rc != LUMI_OK) return rc;
        li = ast->lists[li].next;
    }
    return LUMI_OK;
}

static int compile_if(lumi_bytecode* bc, const lumi_ast* ast, lumi_symtab* symtab, const lumi_node* n, lumi_id stmt)
{
    lumi_u16 jfalse;
    lumi_u16 jend;
    int rc;
    rc = lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_JUMP_IF_FALSE, stmt, n->as.if_.cond, 0u, 0u, &jfalse);
    if (rc != LUMI_OK) return rc;
    rc = compile_list(bc, ast, symtab, n->as.if_.then_body);
    if (rc != LUMI_OK) return rc;
    if (n->as.if_.else_body != LUMI_ID_NONE) {
        rc = lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_JUMP, stmt, lumi_slice_from_parts(0, 0u), 0u, 0u, &jend);
        if (rc != LUMI_OK) return rc;
        rc = lumi_bytecode_patch_x(bc, jfalse, (lumi_u32)bc->len);
        if (rc != LUMI_OK) return rc;
        rc = compile_list(bc, ast, symtab, n->as.if_.else_body);
        if (rc != LUMI_OK) return rc;
        rc = lumi_bytecode_patch_x(bc, jend, (lumi_u32)bc->len);
        if (rc != LUMI_OK) return rc;
    } else {
        rc = lumi_bytecode_patch_x(bc, jfalse, (lumi_u32)bc->len);
        if (rc != LUMI_OK) return rc;
    }
    return LUMI_OK;
}

static int compile_while(lumi_bytecode* bc, const lumi_ast* ast, lumi_symtab* symtab, const lumi_node* n, lumi_id stmt)
{
    lumi_u16 start;
    lumi_u16 jfalse;
    int rc;
    start = bc->len;
    rc = lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_JUMP_IF_FALSE, stmt, n->as.while_.cond, 0u, 0u, &jfalse);
    if (rc != LUMI_OK) return rc;
    rc = compile_list(bc, ast, symtab, n->as.while_.body);
    if (rc != LUMI_OK) return rc;
    rc = lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_JUMP, stmt, lumi_slice_from_parts(0, 0u), (lumi_u32)start, 0u, 0);
    if (rc != LUMI_OK) return rc;
    return lumi_bytecode_patch_x(bc, jfalse, (lumi_u32)bc->len);
}

static int compile_repeat(lumi_bytecode* bc, const lumi_ast* ast, lumi_symtab* symtab, const lumi_node* n, lumi_id stmt)
{
    lumi_u16 begin_pc;
    int rc;
    rc = lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_REPEAT_BEGIN, stmt, lumi_slice_from_parts(0, 0u), n->as.repeat_.count, 0u, &begin_pc);
    if (rc != LUMI_OK) return rc;
    rc = compile_list(bc, ast, symtab, n->as.repeat_.body);
    if (rc != LUMI_OK) return rc;
    rc = lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_REPEAT_END, stmt, lumi_slice_from_parts(0, 0u), (lumi_u32)begin_pc, n->as.repeat_.every_ms, 0);
    if (rc != LUMI_OK) return rc;
    return lumi_bytecode_patch_y(bc, begin_pc, (lumi_u32)bc->len);
}

static int compile_stmt(lumi_bytecode* bc, const lumi_ast* ast, lumi_symtab* symtab, lumi_id stmt)
{
    const lumi_node* n;
    LUMI_UNUSED(symtab);
    if (stmt == LUMI_ID_NONE) return LUMI_OK;
    n = &ast->nodes[stmt];
    switch (n->kind) {
        case LUMI_NODE_STMT_CMD:
            return lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_CALL, stmt, n->as.cmd.verb, 0u, 0u, 0);
        case LUMI_NODE_STMT_GO:
            return lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_GO, stmt, n->as.go_.target, 0u, 0u, 0);
        case LUMI_NODE_STMT_WAIT:
            return lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_WAIT, stmt, lumi_slice_from_parts(0, 0u), n->as.wait_.ms, 0u, 0);
        case LUMI_NODE_STMT_RESTART:
            return lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_RESTART, stmt, lumi_slice_from_parts(0, 0u), 0u, 0u, 0);
        case LUMI_NODE_STMT_NOTE:
            return lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_NOTE, stmt, n->as.note_.text, 0u, 0u, 0);
        case LUMI_NODE_STMT_SET:
            return lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_SET, stmt, n->as.set_.name, 0u, 0u, 0);
        case LUMI_NODE_STMT_CALL:
            return lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_CALL_BLOCK, stmt, n->as.call_.target, 0u, 0u, 0);
        case LUMI_NODE_STMT_RETURN:
            return lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_RETURN_VALUE, stmt, n->as.return_.value, 0u, 0u, 0);
        case LUMI_NODE_STMT_EMIT:
            return lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_EMIT, stmt, n->as.emit_.event_name, 0u, 0u, 0);
        case LUMI_NODE_STMT_IF:
            return compile_if(bc, ast, symtab, n, stmt);
        case LUMI_NODE_STMT_WHILE:
            return compile_while(bc, ast, symtab, n, stmt);
        case LUMI_NODE_STMT_REPEAT:
            return compile_repeat(bc, ast, symtab, n, stmt);
        default:
            return LUMI_OK;
    }
}

int lumi_bytecode_from_ir(lumi_bytecode* bc, const lumi_ir* ir, const lumi_ast* ast, lumi_symtab* symtab)
{
    lumi_u16 i;
    int rc;
    if (bc == 0 || ir == 0 || ast == 0 || symtab == 0) return LUMI_ERR_BAD_ARG;
    lumi_bytecode_reset(bc);
    for (i = 0u; i < ir->len; i = (lumi_u16)(i + 1u)) {
        const lumi_ir_instr* ins;
        ins = &ir->code[i];
        if (ins->op == (lumi_u8)LUMI_IR_BLOCK) {
            rc = lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_ENTER_BLOCK, ins->node, ins->text, 0u, 0u, 0);
            if (rc != LUMI_OK) return rc;
            rc = lumi_symtab_set_aux(symtab, ins->text, (lumi_u8)LUMI_SYM_BLOCK, (lumi_u32)(bc->len - 1u));
            if (rc != LUMI_OK) return rc;
        } else if (ins->op == (lumi_u8)LUMI_IR_EVENT) {
            rc = lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_ENTER_BLOCK, ins->node, ins->text, 0u, 0u, 0);
            if (rc != LUMI_OK) return rc;
            rc = lumi_symtab_set_aux(symtab, ins->text, (lumi_u8)LUMI_SYM_EVENT, (lumi_u32)(bc->len - 1u));
            if (rc != LUMI_OK) return rc;
        } else if (ins->op == (lumi_u8)LUMI_IR_STMT) {
            rc = compile_stmt(bc, ast, symtab, ins->node);
            if (rc != LUMI_OK) return rc;
        } else if (ins->op == (lumi_u8)LUMI_IR_RET) {
            rc = lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_RET, ins->node, lumi_slice_from_parts(0, 0u), 0u, 0u, 0);
            if (rc != LUMI_OK) return rc;
        } else if (ins->op == (lumi_u8)LUMI_IR_END) {
            rc = lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_END, LUMI_ID_NONE, lumi_slice_from_parts(0, 0u), 0u, 0u, 0);
            if (rc != LUMI_OK) return rc;
        }
    }
    if (bc->len == 0u || bc->code[bc->len - 1u].op != (lumi_u8)LUMI_OP_END) {
        rc = lumi_bytecode_emit(bc, (lumi_u8)LUMI_OP_END, LUMI_ID_NONE, lumi_slice_from_parts(0, 0u), 0u, 0u, 0);
        if (rc != LUMI_OK) return rc;
    }
    return LUMI_OK;
}

