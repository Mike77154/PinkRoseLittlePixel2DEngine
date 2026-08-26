#ifndef GK_OPCODES_H
#define GK_OPCODES_H

typedef enum GK_Opcode
{
    GK_OP_RULE = 0,
    GK_OP_SELF,
    GK_OP_SYSTEM,
    GK_OP_CALL,
    GK_OP_EMIT,
    GK_OP_HALT,
    GK_OP_END_RULE,
    GK_OP_END_EVENT
} GK_Opcode;

const char *gk_opcode_name(GK_Opcode opcode);

#endif
