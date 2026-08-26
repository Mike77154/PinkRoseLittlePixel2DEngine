#include "lumi_types.h"

const char* lumi_type_name(lumi_u8 type)
{
    switch (type) {
        case LUMI_TYPE_NONE: return "none";
        case LUMI_TYPE_NULL: return "null";
        case LUMI_TYPE_BOOL: return "bool";
        case LUMI_TYPE_I32: return "i32";
        case LUMI_TYPE_U32: return "u32";
        case LUMI_TYPE_FIXED: return "fixed";
        case LUMI_TYPE_STRING: return "string";
        case LUMI_TYPE_SYMBOL: return "symbol";
        case LUMI_TYPE_NODE: return "node";
        case LUMI_TYPE_BLOCK: return "block";
        case LUMI_TYPE_ACTION: return "action";
        default: return "unknown";
    }
}

lumi_fixed lumi_fixed_from_i32(lumi_i32 v)
{
    return (lumi_fixed)(v * (lumi_i32)LUMI_FIXED_ONE);
}

lumi_i32 lumi_fixed_to_i32(lumi_fixed v)
{
    return (lumi_i32)(v / (lumi_i32)LUMI_FIXED_ONE);
}

lumi_fixed lumi_fixed_from_parts(lumi_i32 whole, lumi_u32 frac_1000)
{
    lumi_i32 sign;
    lumi_i32 frac;
    sign = 1;
    if (whole < 0) sign = -1;
    if (frac_1000 > 999u) frac_1000 = 999u;
    frac = (lumi_i32)((frac_1000 * (lumi_u32)LUMI_FIXED_ONE) / 1000u);
    return (lumi_fixed)(whole * (lumi_i32)LUMI_FIXED_ONE + sign * frac);
}

lumi_fixed lumi_fixed_add(lumi_fixed a, lumi_fixed b)
{
    return (lumi_fixed)(a + b);
}

lumi_fixed lumi_fixed_sub(lumi_fixed a, lumi_fixed b)
{
    return (lumi_fixed)(a - b);
}

lumi_fixed lumi_fixed_mul(lumi_fixed a, lumi_fixed b)
{
    lumi_i32 aa;
    lumi_i32 bb;
    aa = (lumi_i32)(a / 256L);
    bb = (lumi_i32)(b / 256L);
    return (lumi_fixed)(aa * bb);
}

lumi_fixed lumi_fixed_div(lumi_fixed a, lumi_fixed b)
{
    lumi_i32 aa;
    lumi_i32 bb;
    if (b == 0) return 0;
    aa = (lumi_i32)(a * 256L);
    bb = (lumi_i32)(b / 256L);
    if (bb == 0) return 0;
    return (lumi_fixed)(aa / bb);
}

lumi_fixed lumi_fixed_parse(lumi_slice s, int* ok)
{
    lumi_u16 i;
    lumi_u16 dot;
    lumi_slice whole_s;
    lumi_i32 whole;
    lumi_u32 frac;
    lumi_u32 scale;
    int ok_int;
    dot = 0xFFFFu;
    if (ok != 0) *ok = 0;
    if (s.ptr == 0 || s.len == 0u) return 0;
    for (i = 0u; i < s.len; i = (lumi_u16)(i + 1u)) {
        if (s.ptr[i] == '.') {
            dot = i;
            break;
        }
    }
    if (dot == 0xFFFFu) {
        whole = lumi_parse_i32_slice(s, &ok_int);
        if (!ok_int) return 0;
        if (ok != 0) *ok = 1;
        return lumi_fixed_from_i32(whole);
    }
    whole_s.ptr = s.ptr;
    whole_s.len = dot;
    whole = lumi_parse_i32_slice(whole_s, &ok_int);
    if (!ok_int) return 0;
    frac = 0u;
    scale = 1u;
    i = (lumi_u16)(dot + 1u);
    while (i < s.len && scale < 1000u) {
        char c;
        c = s.ptr[i];
        if (c < '0' || c > '9') return 0;
        frac = (lumi_u32)(frac * 10u + (lumi_u32)(c - '0'));
        scale = scale * 10u;
        i = (lumi_u16)(i + 1u);
    }
    while (scale < 1000u) {
        frac = frac * 10u;
        scale = scale * 10u;
    }
    if (ok != 0) *ok = 1;
    return lumi_fixed_from_parts(whole, frac);
}

void lumi_fixed_to_cstr(lumi_fixed v, char* out, lumi_u16 out_cap)
{
    lumi_i32 whole;
    lumi_i32 frac;
    char a[24];
    char b[8];
    lumi_u16 i;
    lumi_u16 j;
    if (out_cap == 0u) return;
    whole = lumi_fixed_to_i32(v);
    frac = (lumi_i32)(v - whole * (lumi_i32)LUMI_FIXED_ONE);
    if (frac < 0) frac = -frac;
    frac = (lumi_i32)((frac * 1000L) / (lumi_i32)LUMI_FIXED_ONE);
    lumi_i32_to_cstr(whole, a, (lumi_u16)sizeof(a));
    lumi_i32_to_cstr(frac, b, (lumi_u16)sizeof(b));
    i = 0u;
    j = 0u;
    while (a[j] != '\0' && i < (lumi_u16)(out_cap - 1u)) {
        out[i] = a[j];
        i = (lumi_u16)(i + 1u);
        j = (lumi_u16)(j + 1u);
    }
    if (i < (lumi_u16)(out_cap - 1u)) {
        out[i] = '.';
        i = (lumi_u16)(i + 1u);
    }
    if (frac < 100L && i < (lumi_u16)(out_cap - 1u)) { out[i] = '0'; i = (lumi_u16)(i + 1u); }
    if (frac < 10L && i < (lumi_u16)(out_cap - 1u)) { out[i] = '0'; i = (lumi_u16)(i + 1u); }
    j = 0u;
    while (b[j] != '\0' && i < (lumi_u16)(out_cap - 1u)) {
        out[i] = b[j];
        i = (lumi_u16)(i + 1u);
        j = (lumi_u16)(j + 1u);
    }
    out[i] = '\0';
}
