#include "atln/atln_ir.h"

ATLN_Result atln_ir_init(ATLN_IrProgram *ir, ATLN_Arena *arena, int capacity)
{
    if (ir == 0 || arena == 0 || capacity <= 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    ir->code = (ATLN_IrInstr *) atln_arena_alloc_zero(arena, sizeof(ATLN_IrInstr) * (size_t) capacity, sizeof(void *));
    if (ir->code == 0) {
        return ATLN_ERR_OOM;
    }
    ir->count = 0;
    ir->capacity = capacity;
    return ATLN_OK;
}

ATLN_Result atln_ir_emit(ATLN_IrProgram *ir, ATLN_IrOp op, int a, int b, int c, int d, int line)
{
    ATLN_IrInstr *ins;
    if (ir == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (ir->count >= ir->capacity) {
        return ATLN_ERR_OVERFLOW;
    }
    ins = &ir->code[ir->count];
    ins->op = op;
    ins->a = a;
    ins->b = b;
    ins->c = c;
    ins->d = d;
    ins->line = line;
    ir->count = ir->count + 1;
    return ATLN_OK;
}

const char *atln_ir_op_name(ATLN_IrOp op)
{
    switch (op) {
    case ATLN_IR_LABEL: return "LABEL";
    case ATLN_IR_NOP: return "NOP";
    case ATLN_IR_PUSH_FRAME: return "PUSH_FRAME";
    case ATLN_IR_POP_FRAME: return "POP_FRAME";
    case ATLN_IR_RESET_FRAME: return "RESET_FRAME";
    case ATLN_IR_SET_PROP: return "SET_PROP";
    case ATLN_IR_PAUSE: return "PAUSE";
    case ATLN_IR_INTERP_BEGIN: return "INTERP_BEGIN";
    case ATLN_IR_CALL_FUNCTION: return "CALL_FUNCTION";
    case ATLN_IR_SET_CHILD: return "SET_CHILD";
    case ATLN_IR_TRANSFORM_EXPR: return "TRANSFORM_EXPR";
    case ATLN_IR_CONTAINS_BLOCK: return "CONTAINS_BLOCK";
    case ATLN_IR_TIME_GATE: return "TIME_GATE";
    case ATLN_IR_EMIT_EVENT: return "EMIT_EVENT";
    case ATLN_IR_WAIT_EVENT: return "WAIT_EVENT";
    case ATLN_IR_SET_TIMEBASE_AT: return "SET_TIMEBASE_AT";
    case ATLN_IR_JUMP: return "JUMP";
    case ATLN_IR_REPEAT: return "REPEAT";
    case ATLN_IR_JOIN_INIT: return "JOIN_INIT";
    case ATLN_IR_FORK: return "FORK";
    case ATLN_IR_ARRIVE: return "ARRIVE";
    case ATLN_IR_WAIT_JOIN: return "WAIT_JOIN";
    case ATLN_IR_CHOICE: return "CHOICE";
    case ATLN_IR_END_THREAD: return "END_THREAD";
    case ATLN_IR_END: return "END";
    default: return "UNKNOWN";
    }
}
