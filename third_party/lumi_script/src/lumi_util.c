#include "lumi_util.h"

lumi_bool lumi_char_is_space(char c)
{
    if (c == ' ') return LUMI_TRUE;
    if (c == '\t') return LUMI_TRUE;
    if (c == '\v') return LUMI_TRUE;
    if (c == '\f') return LUMI_TRUE;
    if (c == '\r') return LUMI_TRUE;
    return LUMI_FALSE;
}

lumi_bool lumi_char_is_newline(char c)
{
    return (c == '\n') ? LUMI_TRUE : LUMI_FALSE;
}

lumi_bool lumi_char_is_digit(char c)
{
    return (c >= '0' && c <= '9') ? LUMI_TRUE : LUMI_FALSE;
}

lumi_bool lumi_char_is_alpha(char c)
{
    if (c >= 'A' && c <= 'Z') return LUMI_TRUE;
    if (c >= 'a' && c <= 'z') return LUMI_TRUE;
    if (c == '_') return LUMI_TRUE;
    return LUMI_FALSE;
}

lumi_bool lumi_char_is_alnum(char c)
{
    if (lumi_char_is_alpha(c)) return LUMI_TRUE;
    if (lumi_char_is_digit(c)) return LUMI_TRUE;
    return LUMI_FALSE;
}

lumi_bool lumi_char_is_ident_start(char c)
{
    return lumi_char_is_alpha(c);
}

lumi_bool lumi_char_is_ident_part(char c)
{
    if (lumi_char_is_alnum(c)) return LUMI_TRUE;
    if (c == '.') return LUMI_TRUE;
    if (c == '-') return LUMI_TRUE;
    if (c == '_') return LUMI_TRUE;
    return LUMI_FALSE;
}

char lumi_char_lower(char c)
{
    if (c >= 'A' && c <= 'Z') return (char)(c - 'A' + 'a');
    return c;
}

lumi_u32 lumi_u32_min(lumi_u32 a, lumi_u32 b)
{
    return (a < b) ? a : b;
}

lumi_u32 lumi_u32_max(lumi_u32 a, lumi_u32 b)
{
    return (a > b) ? a : b;
}

lumi_u32 lumi_u32_clamp(lumi_u32 v, lumi_u32 lo, lumi_u32 hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

int lumi_u32_add_checked(lumi_u32 a, lumi_u32 b, lumi_u32* out)
{
    lumi_u32 maxv;
    if (out == 0) return LUMI_ERR_BAD_ARG;
    maxv = (lumi_u32)(~0UL);
    if (b > maxv - a) return LUMI_ERR_RANGE;
    *out = a + b;
    return LUMI_OK;
}

int lumi_u32_mul_checked(lumi_u32 a, lumi_u32 b, lumi_u32* out)
{
    lumi_u32 maxv;
    if (out == 0) return LUMI_ERR_BAD_ARG;
    maxv = (lumi_u32)(~0UL);
    if (a != 0u && b > maxv / a) return LUMI_ERR_RANGE;
    *out = a * b;
    return LUMI_OK;
}

lumi_slice lumi_slice_trim(lumi_slice s)
{
    lumi_u16 a;
    lumi_u16 b;
    a = 0u;
    b = s.len;
    while (a < b) {
        char c;
        c = s.ptr[a];
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n') break;
        a = (lumi_u16)(a + 1u);
    }
    while (b > a) {
        char c;
        c = s.ptr[b - 1u];
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n') break;
        b = (lumi_u16)(b - 1u);
    }
    return lumi_slice_from_parts(s.ptr + a, (lumi_u16)(b - a));
}

int lumi_slice_find_cstr(lumi_slice s, const char* needle, lumi_u16* out_pos)
{
    lumi_u16 i;
    lumi_u16 n;
    if (needle == 0) return LUMI_ERR_BAD_ARG;
    n = lumi_cstr_len(needle);
    if (n == 0u || s.ptr == 0 || s.len < n) return LUMI_ERR_NOT_FOUND;
    for (i = 0u; i <= (lumi_u16)(s.len - n); i = (lumi_u16)(i + 1u)) {
        lumi_u16 j;
        lumi_bool ok;
        ok = LUMI_TRUE;
        for (j = 0u; j < n; j = (lumi_u16)(j + 1u)) {
            if (s.ptr[i + j] != needle[j]) ok = LUMI_FALSE;
        }
        if (ok) {
            if (out_pos != 0) *out_pos = i;
            return LUMI_OK;
        }
    }
    return LUMI_ERR_NOT_FOUND;
}
