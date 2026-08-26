#include "types.h"

const char *types_value_kind_name(CplValueKind kind)
{
    switch (kind) {
    case CPL_VALUE_EMPTY: return "empty";
    case CPL_VALUE_SYMBOL: return "symbol";
    case CPL_VALUE_FIXED: return "fixed";
    }
    return "unknown";
}
