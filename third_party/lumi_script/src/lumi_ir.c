#include "lumi_ir.h"

void lumi_ir_init(lumi_ir* ir, lumi_ir_instr* buf, lumi_u16 cap)
{
    ir->code = buf;
    ir->cap = cap;
    ir->len = 0u;
}

void lumi_ir_reset(lumi_ir* ir)
{
    if (ir != 0) ir->len = 0u;
}

int lumi_ir_emit(lumi_ir* ir, lumi_u8 op, lumi_u8 kind, lumi_id node, lumi_slice text, lumi_u32 aux, lumi_u16* out_pc)
{
    lumi_u16 pc;
    if (ir == 0 || ir->code == 0) return LUMI_ERR_BAD_ARG;
    if (ir->len >= ir->cap) return LUMI_ERR_OOM;
    pc = ir->len;
    ir->code[pc].op = op;
    ir->code[pc].kind = kind;
    ir->code[pc].flags = 0u;
    ir->code[pc].node = node;
    ir->code[pc].text = text;
    ir->code[pc].aux = aux;
    ir->len = (lumi_u16)(ir->len + 1u);
    if (out_pc != 0) *out_pc = pc;
    return LUMI_OK;
}

static int ir_emit_stmt_list(lumi_ir* ir, const lumi_ast* ast, lumi_id list)
{
    lumi_id li;
    int rc;
    li = list;
    while (li != LUMI_ID_NONE) {
        lumi_id item;
        item = ast->lists[li].item;
        rc = lumi_ir_emit(ir, (lumi_u8)LUMI_IR_STMT, ast->nodes[item].kind, item,
                          lumi_slice_from_parts(0, 0u), 0u, 0);
        if (rc != LUMI_OK) return rc;
        li = ast->lists[li].next;
    }
    return LUMI_OK;
}

int lumi_ir_from_ast(lumi_ir* ir, const lumi_ast* ast)
{
    const lumi_node* root;
    lumi_id li;
    int rc;
    if (ir == 0 || ast == 0 || ast->root == LUMI_ID_NONE) return LUMI_ERR_BAD_ARG;
    lumi_ir_reset(ir);
    root = &ast->nodes[ast->root];
    if (root->kind != LUMI_NODE_PROGRAM) return LUMI_ERR_PARSE;
    li = root->as.program.items;
    while (li != LUMI_ID_NONE) {
        lumi_id item;
        const lumi_node* n;
        item = ast->lists[li].item;
        n = &ast->nodes[item];
        if (n->kind == LUMI_NODE_BLOCK) {
            rc = lumi_ir_emit(ir, (lumi_u8)LUMI_IR_BLOCK, n->as.block.block_kind, item,
                              n->as.block.name, 0u, 0);
            if (rc != LUMI_OK) return rc;
            rc = ir_emit_stmt_list(ir, ast, n->as.block.body);
            if (rc != LUMI_OK) return rc;
            rc = lumi_ir_emit(ir, (lumi_u8)LUMI_IR_RET, 0u, item,
                              lumi_slice_from_parts(0, 0u), 0u, 0);
            if (rc != LUMI_OK) return rc;
        } else if (n->kind == LUMI_NODE_EVENT) {
            rc = lumi_ir_emit(ir, (lumi_u8)LUMI_IR_EVENT, 0u, item, n->as.event.spec, 0u, 0);
            if (rc != LUMI_OK) return rc;
            rc = ir_emit_stmt_list(ir, ast, n->as.event.body);
            if (rc != LUMI_OK) return rc;
            rc = lumi_ir_emit(ir, (lumi_u8)LUMI_IR_RET, 0u, item,
                              lumi_slice_from_parts(0, 0u), 0u, 0);
            if (rc != LUMI_OK) return rc;
        }
        li = ast->lists[li].next;
    }
    return lumi_ir_emit(ir, (lumi_u8)LUMI_IR_END, 0u, LUMI_ID_NONE, lumi_slice_from_parts(0, 0u), 0u, 0);
}

const char* lumi_ir_op_name(lumi_u8 op)
{
    switch (op) {
        case LUMI_IR_NOP: return "nop";
        case LUMI_IR_BLOCK: return "block";
        case LUMI_IR_EVENT: return "event";
        case LUMI_IR_STMT: return "stmt";
        case LUMI_IR_RET: return "ret";
        case LUMI_IR_END: return "end";
        default: return "unknown";
    }
}
