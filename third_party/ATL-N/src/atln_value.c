#include "atln/atln_value.h"

ATLN_Value atln_value_none(void)
{
    ATLN_Value v;
    v.kind = ATLN_VALUE_NONE;
    v.text.ptr = 0;
    v.text.len = 0;
    v.fixed_value = 0;
    v.symbol_id = -1;
    v.line = 0;
    v.column = 0;
    return v;
}

ATLN_Value atln_value_fixed(ATLN_Fixed value, ATLN_Span text, int line, int column)
{
    ATLN_Value v;
    v = atln_value_none();
    v.kind = ATLN_VALUE_FIXED;
    v.fixed_value = value;
    v.text = text;
    v.line = line;
    v.column = column;
    return v;
}

ATLN_Value atln_value_symbol(int symbol_id, ATLN_Span text, int line, int column)
{
    ATLN_Value v;
    v = atln_value_none();
    v.kind = ATLN_VALUE_SYMBOL;
    v.symbol_id = symbol_id;
    v.text = text;
    v.line = line;
    v.column = column;
    return v;
}

ATLN_Value atln_value_string(ATLN_Span text, int line, int column)
{
    ATLN_Value v;
    v = atln_value_none();
    v.kind = ATLN_VALUE_STRING;
    v.text = text;
    v.line = line;
    v.column = column;
    return v;
}

ATLN_Value atln_value_expr(ATLN_Span text, int line, int column)
{
    ATLN_Value v;
    v = atln_value_none();
    v.kind = ATLN_VALUE_EXPR;
    v.text = text;
    v.line = line;
    v.column = column;
    return v;
}

ATLN_Value atln_value_bool(ATLN_Bool value, ATLN_Span text, int line, int column)
{
    ATLN_Value v;
    v = atln_value_none();
    v.kind = ATLN_VALUE_BOOL;
    v.fixed_value = value ? ATLN_FIXED_ONE : 0;
    v.text = text;
    v.line = line;
    v.column = column;
    return v;
}
