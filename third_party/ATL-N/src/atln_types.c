#include "atln/atln_types.h"

static void atln_copy_message(char *dst, const char *src, int max_len)
{
    int i;
    if (dst == 0 || max_len <= 0) {
        return;
    }
    if (src == 0) {
        dst[0] = '\0';
        return;
    }
    i = 0;
    while (i < max_len - 1 && src[i] != '\0') {
        dst[i] = src[i];
        i = i + 1;
    }
    dst[i] = '\0';
}

void atln_diag_clear(ATLN_Diagnostic *diag)
{
    if (diag == 0) {
        return;
    }
    diag->code = ATLN_OK;
    diag->line = 0;
    diag->column = 0;
    diag->message[0] = '\0';
}

void atln_diag_set(ATLN_Diagnostic *diag, ATLN_Result code, int line, int column, const char *message)
{
    if (diag == 0) {
        return;
    }
    if (diag->code != ATLN_OK) {
        return;
    }
    diag->code = code;
    diag->line = line;
    diag->column = column;
    atln_copy_message(diag->message, message, (int) sizeof(diag->message));
}

ATLN_Span atln_span_make(const char *ptr, int len)
{
    ATLN_Span s;
    s.ptr = ptr;
    s.len = len;
    return s;
}

ATLN_Bool atln_span_eq(ATLN_Span a, ATLN_Span b)
{
    int i;
    if (a.len != b.len) {
        return ATLN_FALSE;
    }
    i = 0;
    while (i < a.len) {
        if (a.ptr[i] != b.ptr[i]) {
            return ATLN_FALSE;
        }
        i = i + 1;
    }
    return ATLN_TRUE;
}

int atln_cstr_len(const char *s)
{
    int n;
    n = 0;
    if (s == 0) {
        return 0;
    }
    while (s[n] != '\0') {
        n = n + 1;
    }
    return n;
}

ATLN_Bool atln_span_eq_cstr(ATLN_Span a, const char *b)
{
    ATLN_Span bs;
    bs.ptr = b;
    bs.len = atln_cstr_len(b);
    return atln_span_eq(a, bs);
}

ATLN_Fixed atln_fixed_from_int(long value)
{
    return (ATLN_Fixed) (value << ATLN_FIXED_SHIFT);
}

long atln_fixed_to_int(ATLN_Fixed value)
{
    return (long) (value >> ATLN_FIXED_SHIFT);
}

ATLN_Fixed atln_fixed_abs(ATLN_Fixed value)
{
    if (value < 0) {
        return -value;
    }
    return value;
}

ATLN_Fixed atln_fixed_mul(ATLN_Fixed a, ATLN_Fixed b)
{
    return (ATLN_Fixed) ((a * b) >> ATLN_FIXED_SHIFT);
}

ATLN_Fixed atln_fixed_div(ATLN_Fixed a, ATLN_Fixed b)
{
    if (b == 0) {
        if (a < 0) {
            return (ATLN_Fixed) (-2147483647L);
        }
        return (ATLN_Fixed) 2147483647L;
    }
    return (ATLN_Fixed) ((a << ATLN_FIXED_SHIFT) / b);
}

static ATLN_Bool atln_is_digit_char(int ch)
{
    return (ATLN_Bool) (ch >= '0' && ch <= '9');
}

ATLN_Result atln_fixed_parse(ATLN_Span text, ATLN_Fixed *out_value)
{
    int i;
    int sign;
    long whole;
    long frac;
    long frac_div;
    ATLN_Bool saw_digit;
    ATLN_Fixed result;
    if (out_value == 0 || text.ptr == 0 || text.len <= 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    i = 0;
    sign = 1;
    whole = 0;
    frac = 0;
    frac_div = 1;
    saw_digit = ATLN_FALSE;
    if (i < text.len && text.ptr[i] == '-') {
        sign = -1;
        i = i + 1;
    } else if (i < text.len && text.ptr[i] == '+') {
        i = i + 1;
    }
    while (i < text.len && atln_is_digit_char((unsigned char) text.ptr[i])) {
        saw_digit = ATLN_TRUE;
        whole = whole * 10L + (long) (text.ptr[i] - '0');
        i = i + 1;
    }
    if (i < text.len && text.ptr[i] == '.') {
        i = i + 1;
        while (i < text.len && atln_is_digit_char((unsigned char) text.ptr[i])) {
            saw_digit = ATLN_TRUE;
            if (frac_div < 1000000L) {
                frac = frac * 10L + (long) (text.ptr[i] - '0');
                frac_div = frac_div * 10L;
            }
            i = i + 1;
        }
    }
    if (saw_digit == ATLN_FALSE || i != text.len) {
        return ATLN_ERR_LEX;
    }
    result = (ATLN_Fixed) (whole << ATLN_FIXED_SHIFT);
    if (frac_div > 1L) {
        result = (ATLN_Fixed) (result + (ATLN_Fixed) ((frac * (long) ATLN_FIXED_ONE) / frac_div));
    }
    if (sign < 0) {
        result = -result;
    }
    *out_value = result;
    return ATLN_OK;
}
