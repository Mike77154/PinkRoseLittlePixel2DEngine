#include "lumi_value.h"

lumi_value lumi_value_none(void)
{
    lumi_value v;
    lumi_mem_zero(&v, (lumi_u32)sizeof(v));
    v.type = (lumi_u8)LUMI_TYPE_NONE;
    return v;
}

lumi_value lumi_value_null(void)
{
    lumi_value v;
    v = lumi_value_none();
    v.type = (lumi_u8)LUMI_TYPE_NULL;
    return v;
}

lumi_value lumi_value_bool(lumi_bool b)
{
    lumi_value v;
    v = lumi_value_none();
    v.type = (lumi_u8)LUMI_TYPE_BOOL;
    v.as.b = b;
    return v;
}

lumi_value lumi_value_i32(lumi_i32 x)
{
    lumi_value v;
    v = lumi_value_none();
    v.type = (lumi_u8)LUMI_TYPE_I32;
    v.as.i32 = x;
    return v;
}

lumi_value lumi_value_u32(lumi_u32 x)
{
    lumi_value v;
    v = lumi_value_none();
    v.type = (lumi_u8)LUMI_TYPE_U32;
    v.as.u32 = x;
    return v;
}

lumi_value lumi_value_fixed(lumi_fixed x)
{
    lumi_value v;
    v = lumi_value_none();
    v.type = (lumi_u8)LUMI_TYPE_FIXED;
    v.as.fixed = x;
    return v;
}

lumi_value lumi_value_string(lumi_slice s)
{
    lumi_value v;
    v = lumi_value_none();
    v.type = (lumi_u8)LUMI_TYPE_STRING;
    v.as.str = s;
    return v;
}

lumi_value lumi_value_symbol(lumi_slice s)
{
    lumi_value v;
    v = lumi_value_none();
    v.type = (lumi_u8)LUMI_TYPE_SYMBOL;
    v.as.str = s;
    return v;
}

lumi_value lumi_value_node(lumi_id id)
{
    lumi_value v;
    v = lumi_value_none();
    v.type = (lumi_u8)LUMI_TYPE_NODE;
    v.as.id = id;
    return v;
}

lumi_bool lumi_value_truthy(lumi_value v)
{
    switch (v.type) {
        case LUMI_TYPE_BOOL: return v.as.b ? LUMI_TRUE : LUMI_FALSE;
        case LUMI_TYPE_I32: return (v.as.i32 != 0) ? LUMI_TRUE : LUMI_FALSE;
        case LUMI_TYPE_U32: return (v.as.u32 != 0u) ? LUMI_TRUE : LUMI_FALSE;
        case LUMI_TYPE_FIXED: return (v.as.fixed != 0) ? LUMI_TRUE : LUMI_FALSE;
        case LUMI_TYPE_STRING: return lumi_slice_is_empty(v.as.str) ? LUMI_FALSE : LUMI_TRUE;
        case LUMI_TYPE_SYMBOL: return lumi_slice_is_empty(v.as.str) ? LUMI_FALSE : LUMI_TRUE;
        case LUMI_TYPE_NODE: return (v.as.id != LUMI_ID_NONE) ? LUMI_TRUE : LUMI_FALSE;
        default: return LUMI_FALSE;
    }
}

static lumi_bool slice_is_quoted(lumi_slice s)
{
    if (s.ptr == 0 || s.len < 2u) return LUMI_FALSE;
    if (s.ptr[0] == '"' && s.ptr[s.len - 1u] == '"') return LUMI_TRUE;
    return LUMI_FALSE;
}

int lumi_value_from_slice(lumi_slice s, lumi_value* out)
{
    int ok;
    lumi_u16 i;
    lumi_bool has_dot;
    if (out == 0) return LUMI_ERR_BAD_ARG;
    if (lumi_slice_is_empty(s)) {
        *out = lumi_value_none();
        return LUMI_OK;
    }
    if (lumi_slice_eq_cstr(s, "null")) { *out = lumi_value_null(); return LUMI_OK; }
    if (lumi_slice_eq_cstr(s, "true")) { *out = lumi_value_bool(LUMI_TRUE); return LUMI_OK; }
    if (lumi_slice_eq_cstr(s, "false")) { *out = lumi_value_bool(LUMI_FALSE); return LUMI_OK; }
    if (slice_is_quoted(s)) {
        lumi_slice body;
        body.ptr = s.ptr + 1;
        body.len = (lumi_u16)(s.len - 2u);
        *out = lumi_value_string(body);
        return LUMI_OK;
    }
    has_dot = LUMI_FALSE;
    for (i = 0u; i < s.len; i = (lumi_u16)(i + 1u)) {
        if (s.ptr[i] == '.') has_dot = LUMI_TRUE;
    }
    if (has_dot) {
        lumi_fixed f;
        f = lumi_fixed_parse(s, &ok);
        if (ok) { *out = lumi_value_fixed(f); return LUMI_OK; }
    } else {
        lumi_i32 iv;
        iv = lumi_parse_i32_slice(s, &ok);
        if (ok) { *out = lumi_value_i32(iv); return LUMI_OK; }
    }
    *out = lumi_value_symbol(s);
    return LUMI_OK;
}

void lumi_value_to_cstr(lumi_value v, char* out, lumi_u16 out_cap)
{
    if (out_cap == 0u) return;
    switch (v.type) {
        case LUMI_TYPE_NULL:
            lumi_mem_copy(out, "null", 5u);
            return;
        case LUMI_TYPE_BOOL:
            if (v.as.b) lumi_mem_copy(out, "true", 5u);
            else lumi_mem_copy(out, "false", 6u);
            return;
        case LUMI_TYPE_I32:
            lumi_i32_to_cstr(v.as.i32, out, out_cap);
            return;
        case LUMI_TYPE_U32:
            lumi_u32_to_cstr(v.as.u32, out, out_cap);
            return;
        case LUMI_TYPE_FIXED:
            lumi_fixed_to_cstr(v.as.fixed, out, out_cap);
            return;
        case LUMI_TYPE_STRING:
        case LUMI_TYPE_SYMBOL: {
            lumi_u16 i;
            i = 0u;
            while (i < v.as.str.len && i < (lumi_u16)(out_cap - 1u)) {
                out[i] = v.as.str.ptr[i];
                i = (lumi_u16)(i + 1u);
            }
            out[i] = '\0';
            return;
        }
        default:
            lumi_mem_copy(out, "none", 5u);
            return;
    }
}
