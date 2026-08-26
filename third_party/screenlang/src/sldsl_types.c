#include "sldsl_internal.h"

const char *sldsl_node_kind_name(int kind)
{
    switch (kind) {
        case SLDSL_NODE_ROOT: return "ROOT";
        case SLDSL_NODE_SCREEN: return "SCREEN";
        case SLDSL_NODE_STYLE: return "STYLE";
        case SLDSL_NODE_TRANSLATE: return "TRANSLATE";
        case SLDSL_NODE_STMT: return "STMT";
        case SLDSL_NODE_PROP: return "PROP";
        case SLDSL_NODE_IF: return "IF";
        case SLDSL_NODE_ELIF: return "ELIF";
        case SLDSL_NODE_ELSE: return "ELSE";
        case SLDSL_NODE_SHOWIF: return "SHOWIF";
        case SLDSL_NODE_FOR: return "FOR";
        case SLDSL_NODE_ON: return "ON";
        case SLDSL_NODE_USE: return "USE";
        case SLDSL_NODE_TRANSCLUDE: return "TRANSCLUDE";
        case SLDSL_NODE_DEFAULT: return "DEFAULT";
        case SLDSL_NODE_HAS: return "HAS";
        case SLDSL_NODE_PYTHON: return "PYTHON";
        case SLDSL_NODE_RAW: return "RAW";
    }
    return "INVALID";
}
