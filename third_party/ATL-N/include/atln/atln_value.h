#ifndef ATLN_VALUE_H
#define ATLN_VALUE_H

#include "atln_symtab.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ATLN_ValueKind {
    ATLN_VALUE_NONE = 0,
    ATLN_VALUE_FIXED,
    ATLN_VALUE_INT,
    ATLN_VALUE_BOOL,
    ATLN_VALUE_SYMBOL,
    ATLN_VALUE_STRING,
    ATLN_VALUE_EXPR,
    ATLN_VALUE_RAW
} ATLN_ValueKind;

typedef struct ATLN_Value {
    ATLN_ValueKind kind;
    ATLN_Span text;
    ATLN_Fixed fixed_value;
    int symbol_id;
    int line;
    int column;
} ATLN_Value;

ATLN_Value atln_value_none(void);
ATLN_Value atln_value_fixed(ATLN_Fixed value, ATLN_Span text, int line, int column);
ATLN_Value atln_value_symbol(int symbol_id, ATLN_Span text, int line, int column);
ATLN_Value atln_value_string(ATLN_Span text, int line, int column);
ATLN_Value atln_value_expr(ATLN_Span text, int line, int column);
ATLN_Value atln_value_bool(ATLN_Bool value, ATLN_Span text, int line, int column);

#ifdef __cplusplus
}
#endif

#endif
