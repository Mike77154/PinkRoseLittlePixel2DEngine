#include "opcodes.h"

const char *gk_opcode_name(GK_Opcode opcode)
{
    switch (opcode)
    {
        case GK_OP_RULE: return "RULE";
        case GK_OP_SELF: return "SELF";
        case GK_OP_SYSTEM: return "SYSTEM";
        case GK_OP_CALL: return "CALL";
        case GK_OP_EMIT: return "EMIT";
        case GK_OP_HALT: return "HALT";
        case GK_OP_END_RULE: return "END_RULE";
        case GK_OP_END_EVENT: return "END_EVENT";
        default: return "UNKNOWN";
    }
}
