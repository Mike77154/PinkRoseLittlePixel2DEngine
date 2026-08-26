#ifndef LUMI_OPCODES_H
#define LUMI_OPCODES_H

#include "lumi_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum lumi_opcode {
    LUMI_OP_NOP = 0,
    LUMI_OP_ENTER_BLOCK,
    LUMI_OP_CALL,
    LUMI_OP_GO,
    LUMI_OP_WAIT,
    LUMI_OP_JUMP,
    LUMI_OP_JUMP_IF_FALSE,
    LUMI_OP_REPEAT_BEGIN,
    LUMI_OP_REPEAT_END,
    LUMI_OP_RESTART,
    LUMI_OP_NOTE,
    LUMI_OP_SET,
    LUMI_OP_CALL_BLOCK,
    LUMI_OP_RETURN_VALUE,
    LUMI_OP_EMIT,
    LUMI_OP_RET,
    LUMI_OP_END
} lumi_opcode;

const char* lumi_opcode_name(lumi_u8 op);
lumi_bool lumi_opcode_is_jump(lumi_u8 op);
lumi_bool lumi_opcode_is_branch(lumi_u8 op);
lumi_bool lumi_opcode_is_terminal(lumi_u8 op);
lumi_bool lumi_opcode_uses_node(lumi_u8 op);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_OPCODES_H */
