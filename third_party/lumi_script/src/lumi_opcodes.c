#include "lumi_opcodes.h"

const char* lumi_opcode_name(lumi_u8 op)
{
    switch (op) {
        case LUMI_OP_NOP: return "nop";
        case LUMI_OP_ENTER_BLOCK: return "enter_block";
        case LUMI_OP_CALL: return "call";
        case LUMI_OP_GO: return "go";
        case LUMI_OP_WAIT: return "wait";
        case LUMI_OP_JUMP: return "jump";
        case LUMI_OP_JUMP_IF_FALSE: return "jump_if_false";
        case LUMI_OP_REPEAT_BEGIN: return "repeat_begin";
        case LUMI_OP_REPEAT_END: return "repeat_end";
        case LUMI_OP_RESTART: return "restart";
        case LUMI_OP_NOTE: return "note";
        case LUMI_OP_SET: return "set";
        case LUMI_OP_CALL_BLOCK: return "call_block";
        case LUMI_OP_RETURN_VALUE: return "return_value";
        case LUMI_OP_EMIT: return "emit";
        case LUMI_OP_RET: return "ret";
        case LUMI_OP_END: return "end";
        default: return "unknown";
    }
}

lumi_bool lumi_opcode_is_jump(lumi_u8 op)
{
    if (op == (lumi_u8)LUMI_OP_GO) return LUMI_TRUE;
    if (op == (lumi_u8)LUMI_OP_JUMP) return LUMI_TRUE;
    if (op == (lumi_u8)LUMI_OP_JUMP_IF_FALSE) return LUMI_TRUE;
    if (op == (lumi_u8)LUMI_OP_REPEAT_BEGIN) return LUMI_TRUE;
    if (op == (lumi_u8)LUMI_OP_REPEAT_END) return LUMI_TRUE;
    if (op == (lumi_u8)LUMI_OP_RESTART) return LUMI_TRUE;
    return LUMI_FALSE;
}

lumi_bool lumi_opcode_is_branch(lumi_u8 op)
{
    return lumi_opcode_is_jump(op);
}

lumi_bool lumi_opcode_is_terminal(lumi_u8 op)
{
    if (op == (lumi_u8)LUMI_OP_RET) return LUMI_TRUE;
    if (op == (lumi_u8)LUMI_OP_RETURN_VALUE) return LUMI_TRUE;
    if (op == (lumi_u8)LUMI_OP_END) return LUMI_TRUE;
    return LUMI_FALSE;
}

lumi_bool lumi_opcode_uses_node(lumi_u8 op)
{
    if (op == (lumi_u8)LUMI_OP_CALL) return LUMI_TRUE;
    if (op == (lumi_u8)LUMI_OP_GO) return LUMI_TRUE;
    if (op == (lumi_u8)LUMI_OP_WAIT) return LUMI_TRUE;
    if (op == (lumi_u8)LUMI_OP_JUMP_IF_FALSE) return LUMI_TRUE;
    if (op == (lumi_u8)LUMI_OP_SET) return LUMI_TRUE;
    if (op == (lumi_u8)LUMI_OP_CALL_BLOCK) return LUMI_TRUE;
    if (op == (lumi_u8)LUMI_OP_RETURN_VALUE) return LUMI_TRUE;
    if (op == (lumi_u8)LUMI_OP_EMIT) return LUMI_TRUE;
    return LUMI_FALSE;
}
