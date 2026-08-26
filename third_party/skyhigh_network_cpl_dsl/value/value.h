#ifndef CPL_VALUE_H
#define CPL_VALUE_H

#include <stddef.h>

#include "symtab.h"

#define CPL_FIXED_SCALE 10000L
#define CPL_FIXED_FRAC_DIGITS 4

typedef enum CplValueKind {
    CPL_VALUE_EMPTY = 0,
    CPL_VALUE_SYMBOL = 1,
    CPL_VALUE_FIXED = 2
} CplValueKind;

typedef struct CplValue {
    CplValueKind kind;
    int symbol_sym;
    long fixed;
} CplValue;

void value_empty(CplValue *value);
int value_parse_fixed(const char *text, long *out_fixed);
void value_from_symbol(const Symtab *symtab, int symbol_sym, CplValue *out_value);
void value_format(const CplValue *value, const Symtab *symtab, char *buffer, size_t buffer_cap);

#endif
