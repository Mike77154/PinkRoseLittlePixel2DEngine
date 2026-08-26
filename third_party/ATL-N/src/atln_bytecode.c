#include "atln/atln_bytecode.h"

const char *atln_opcode_name(ATLN_OpCode op)
{
    switch (op) {
    case ATLN_OP_NOP: return "NOP";
    case ATLN_OP_PUSH_FRAME: return "PUSH_FRAME";
    case ATLN_OP_POP_FRAME: return "POP_FRAME";
    case ATLN_OP_RESET_FRAME: return "RESET_FRAME";
    case ATLN_OP_SET_PROP: return "SET_PROP";
    case ATLN_OP_PAUSE: return "PAUSE";
    case ATLN_OP_INTERP_BEGIN: return "INTERP_BEGIN";
    case ATLN_OP_CALL_FUNCTION: return "CALL_FUNCTION";
    case ATLN_OP_SET_CHILD: return "SET_CHILD";
    case ATLN_OP_TRANSFORM_EXPR: return "TRANSFORM_EXPR";
    case ATLN_OP_CONTAINS_BLOCK: return "CONTAINS_BLOCK";
    case ATLN_OP_TIME_GATE: return "TIME_GATE";
    case ATLN_OP_EMIT_EVENT: return "EMIT_EVENT";
    case ATLN_OP_WAIT_EVENT: return "WAIT_EVENT";
    case ATLN_OP_SET_TIMEBASE_AT: return "SET_TIMEBASE_AT";
    case ATLN_OP_JUMP: return "JUMP";
    case ATLN_OP_REPEAT: return "REPEAT";
    case ATLN_OP_JOIN_INIT: return "JOIN_INIT";
    case ATLN_OP_FORK: return "FORK";
    case ATLN_OP_ARRIVE: return "ARRIVE";
    case ATLN_OP_WAIT_JOIN: return "WAIT_JOIN";
    case ATLN_OP_CHOICE: return "CHOICE";
    case ATLN_OP_END_THREAD: return "END_THREAD";
    case ATLN_OP_END: return "END";
    default: return "UNKNOWN";
    }
}

ATLN_Result atln_bytecode_init(ATLN_BytecodeBuffer *bc, ATLN_Arena *arena, int capacity)
{
    if (bc == 0 || arena == 0 || capacity <= 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    bc->code = (ATLN_BcInstr *) atln_arena_alloc_zero(arena, sizeof(ATLN_BcInstr) * (size_t) capacity, sizeof(void *));
    if (bc->code == 0) {
        return ATLN_ERR_OOM;
    }
    bc->count = 0;
    bc->capacity = capacity;
    return ATLN_OK;
}

static ATLN_OpCode atln_map_ir_to_op(ATLN_IrOp op)
{
    switch (op) {
    case ATLN_IR_NOP: return ATLN_OP_NOP;
    case ATLN_IR_PUSH_FRAME: return ATLN_OP_PUSH_FRAME;
    case ATLN_IR_POP_FRAME: return ATLN_OP_POP_FRAME;
    case ATLN_IR_RESET_FRAME: return ATLN_OP_RESET_FRAME;
    case ATLN_IR_SET_PROP: return ATLN_OP_SET_PROP;
    case ATLN_IR_PAUSE: return ATLN_OP_PAUSE;
    case ATLN_IR_INTERP_BEGIN: return ATLN_OP_INTERP_BEGIN;
    case ATLN_IR_CALL_FUNCTION: return ATLN_OP_CALL_FUNCTION;
    case ATLN_IR_SET_CHILD: return ATLN_OP_SET_CHILD;
    case ATLN_IR_TRANSFORM_EXPR: return ATLN_OP_TRANSFORM_EXPR;
    case ATLN_IR_CONTAINS_BLOCK: return ATLN_OP_CONTAINS_BLOCK;
    case ATLN_IR_TIME_GATE: return ATLN_OP_TIME_GATE;
    case ATLN_IR_EMIT_EVENT: return ATLN_OP_EMIT_EVENT;
    case ATLN_IR_WAIT_EVENT: return ATLN_OP_WAIT_EVENT;
    case ATLN_IR_SET_TIMEBASE_AT: return ATLN_OP_SET_TIMEBASE_AT;
    case ATLN_IR_JUMP: return ATLN_OP_JUMP;
    case ATLN_IR_REPEAT: return ATLN_OP_REPEAT;
    case ATLN_IR_JOIN_INIT: return ATLN_OP_JOIN_INIT;
    case ATLN_IR_FORK: return ATLN_OP_FORK;
    case ATLN_IR_ARRIVE: return ATLN_OP_ARRIVE;
    case ATLN_IR_WAIT_JOIN: return ATLN_OP_WAIT_JOIN;
    case ATLN_IR_CHOICE: return ATLN_OP_CHOICE;
    case ATLN_IR_END_THREAD: return ATLN_OP_END_THREAD;
    case ATLN_IR_END: return ATLN_OP_END;
    default: return ATLN_OP_NOP;
    }
}

ATLN_Result atln_bytecode_from_ir(const ATLN_IrProgram *ir, ATLN_BytecodeBuffer *bc, ATLN_Diagnostic *diag)
{
    int i;
    int out_pc;
    int label_count;
    int label_id;
    int label_pc[4096];
    ATLN_BcInstr *dst;
    if (ir == 0 || bc == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    i = 0;
    label_count = 0;
    while (i < 4096) {
        label_pc[i] = -1;
        i = i + 1;
    }
    out_pc = 0;
    i = 0;
    while (i < ir->count) {
        if (ir->code[i].op == ATLN_IR_LABEL) {
            label_id = ir->code[i].a;
            if (label_id < 0 || label_id >= 4096) {
                atln_diag_set(diag, ATLN_ERR_COMPILE, ir->code[i].line, 0, "label id out of range");
                return ATLN_ERR_COMPILE;
            }
            label_pc[label_id] = out_pc;
            if (label_id + 1 > label_count) {
                label_count = label_id + 1;
            }
        } else {
            out_pc = out_pc + 1;
        }
        i = i + 1;
    }
    if (out_pc > bc->capacity) {
        atln_diag_set(diag, ATLN_ERR_COMPILE, 0, 0, "bytecode capacity exceeded");
        return ATLN_ERR_OVERFLOW;
    }
    bc->count = 0;
    i = 0;
    while (i < ir->count) {
        if (ir->code[i].op != ATLN_IR_LABEL) {
            dst = &bc->code[bc->count];
            dst->op = atln_map_ir_to_op(ir->code[i].op);
            dst->a = ir->code[i].a;
            dst->b = ir->code[i].b;
            dst->c = ir->code[i].c;
            dst->d = ir->code[i].d;
            dst->line = ir->code[i].line;
            if (ir->code[i].op == ATLN_IR_JUMP || ir->code[i].op == ATLN_IR_FORK || ir->code[i].op == ATLN_IR_REPEAT || ir->code[i].op == ATLN_IR_CONTAINS_BLOCK) {
                label_id = ir->code[i].a;
                if (label_id < 0 || label_id >= label_count || label_pc[label_id] < 0) {
                    atln_diag_set(diag, ATLN_ERR_COMPILE, ir->code[i].line, 0, "unresolved label");
                    return ATLN_ERR_COMPILE;
                }
                dst->a = label_pc[label_id];
            }
            bc->count = bc->count + 1;
        }
        i = i + 1;
    }
    return ATLN_OK;
}
