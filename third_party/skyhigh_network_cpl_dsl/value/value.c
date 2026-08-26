#include "value.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

void value_empty(CplValue *value)
{
    value->kind = CPL_VALUE_EMPTY;
    value->symbol_sym = 0;
    value->fixed = 0L;
}

static int value_is_space(int ch)
{
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

int value_parse_fixed(const char *text, long *out_fixed)
{
    const char *p;
    int sign;
    int saw_digit;
    int frac_digits;
    int extra_nonzero;
    long whole;
    long frac;

    if (text == (const char *)0 || text[0] == '\0') {
        return 0;
    }

    p = text;
    while (value_is_space((unsigned char)*p)) {
        ++p;
    }

    sign = 1;
    if (*p == '-') {
        sign = -1;
        ++p;
    } else if (*p == '+') {
        ++p;
    }

    whole = 0L;
    frac = 0L;
    saw_digit = 0;
    while (isdigit((unsigned char)*p)) {
        saw_digit = 1;
        if (whole > 214748L) {
            return 0;
        }
        whole = (whole * 10L) + (long)(*p - '0');
        ++p;
    }

    frac_digits = 0;
    extra_nonzero = 0;
    if (*p == '.') {
        ++p;
        while (isdigit((unsigned char)*p)) {
            saw_digit = 1;
            if (frac_digits < CPL_FIXED_FRAC_DIGITS) {
                frac = (frac * 10L) + (long)(*p - '0');
                ++frac_digits;
            } else if (*p != '0') {
                extra_nonzero = 1;
            }
            ++p;
        }
    }

    while (value_is_space((unsigned char)*p)) {
        ++p;
    }

    if (!saw_digit || *p != '\0' || extra_nonzero) {
        return 0;
    }

    while (frac_digits < CPL_FIXED_FRAC_DIGITS) {
        frac *= 10L;
        ++frac_digits;
    }

    if (whole > (2147483647L - frac) / CPL_FIXED_SCALE) {
        return 0;
    }

    *out_fixed = ((whole * CPL_FIXED_SCALE) + frac) * (long)sign;
    return 1;
}

void value_from_symbol(const Symtab *symtab, int symbol_sym, CplValue *out_value)
{
    long fixed;
    const char *text;

    value_empty(out_value);
    out_value->symbol_sym = symbol_sym;
    text = symtab_get(symtab, symbol_sym);
    if (value_parse_fixed(text, &fixed)) {
        out_value->kind = CPL_VALUE_FIXED;
        out_value->fixed = fixed;
    } else {
        out_value->kind = CPL_VALUE_SYMBOL;
    }
}

void value_format(const CplValue *value, const Symtab *symtab, char *buffer, size_t buffer_cap)
{
    long fixed;
    long whole;
    long frac;
    int negative;
    int len;

    if (buffer_cap == 0u) {
        return;
    }

    buffer[0] = '\0';
    if (value->kind == CPL_VALUE_EMPTY) {
        return;
    }

    if (value->kind == CPL_VALUE_SYMBOL) {
        const char *text;
        text = symtab_get(symtab, value->symbol_sym);
        if (buffer_cap > 0u) {
            strncpy(buffer, text, buffer_cap - 1u);
            buffer[buffer_cap - 1u] = '\0';
        }
        return;
    }

    fixed = value->fixed;
    negative = 0;
    if (fixed < 0L) {
        negative = 1;
        fixed = -fixed;
    }

    whole = fixed / CPL_FIXED_SCALE;
    frac = fixed % CPL_FIXED_SCALE;

    if (frac == 0L) {
        sprintf(buffer, "%s%ld", negative ? "-" : "", whole);
        return;
    }

    sprintf(buffer, "%s%ld.%04ld", negative ? "-" : "", whole, frac);
    len = (int)strlen(buffer);
    while (len > 0 && buffer[len - 1] == '0') {
        buffer[len - 1] = '\0';
        --len;
    }
}
