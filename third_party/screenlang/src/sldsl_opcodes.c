#include "sldsl_internal.h"

const char *sldsl_opcode_name(int opcode)
{
    switch (opcode) {
        case SLDSL_OP_NODE_BEGIN: return "NODE_BEGIN";
        case SLDSL_OP_CLAUSE: return "CLAUSE";
        case SLDSL_OP_NODE_END: return "NODE_END";
        case SLDSL_OP_HALT: return "HALT";
        case SLDSL_OP_SCREEN_BEGIN: return "SCREEN_BEGIN";
        case SLDSL_OP_SCREEN_END: return "SCREEN_END";
        case SLDSL_OP_DISPLAYABLE_BEGIN: return "DISPLAYABLE_BEGIN";
        case SLDSL_OP_DISPLAYABLE_END: return "DISPLAYABLE_END";
        case SLDSL_OP_PROP_SET: return "PROP_SET";
        case SLDSL_OP_IF_BEGIN: return "IF_BEGIN";
        case SLDSL_OP_IF_END: return "IF_END";
        case SLDSL_OP_ELIF_BEGIN: return "ELIF_BEGIN";
        case SLDSL_OP_ELIF_END: return "ELIF_END";
        case SLDSL_OP_ELSE_BEGIN: return "ELSE_BEGIN";
        case SLDSL_OP_ELSE_END: return "ELSE_END";
        case SLDSL_OP_SHOWIF_BEGIN: return "SHOWIF_BEGIN";
        case SLDSL_OP_SHOWIF_END: return "SHOWIF_END";
        case SLDSL_OP_FOR_BEGIN: return "FOR_BEGIN";
        case SLDSL_OP_FOR_END: return "FOR_END";
        case SLDSL_OP_USE: return "USE";
        case SLDSL_OP_DEFAULT: return "DEFAULT";
        case SLDSL_OP_ACTION: return "ACTION";
    }
    return "INVALID";
}
