#include "lumi_common.h"

lumi_u16 lumi_cstr_len(const char* s)
{
    lumi_u32 n;
    n = 0u;
    if (s == 0) return 0u;
    while (s[n] != '\0') {
        if (n >= 0xFFFFu) return (lumi_u16)0xFFFFu;
        n = n + 1u;
    }
    return (lumi_u16)n;
}

lumi_u32 lumi_cstr_len32(const char* s)
{
    lumi_u32 n;
    n = 0u;
    if (s == 0) return 0u;
    while (s[n] != '\0') {
        n = n + 1u;
    }
    return n;
}

lumi_slice lumi_slice_from_parts(const char* p, lumi_u16 n)
{
    lumi_slice s;
    s.ptr = p;
    s.len = n;
    return s;
}

lumi_slice lumi_slice_from_cstr(const char* s)
{
    return lumi_slice_from_parts(s, lumi_cstr_len(s));
}

lumi_bool lumi_slice_is_empty(lumi_slice s)
{
    if (s.ptr == 0) return LUMI_TRUE;
    if (s.len == 0u) return LUMI_TRUE;
    return LUMI_FALSE;
}

lumi_bool lumi_slice_eq(lumi_slice a, lumi_slice b)
{
    lumi_u16 i;
    if (a.len != b.len) return LUMI_FALSE;
    if (a.len == 0u) return LUMI_TRUE;
    if (a.ptr == 0 || b.ptr == 0) return LUMI_FALSE;
    for (i = 0u; i < a.len; i = (lumi_u16)(i + 1u)) {
        if (a.ptr[i] != b.ptr[i]) return LUMI_FALSE;
    }
    return LUMI_TRUE;
}

lumi_bool lumi_slice_eq_cstr(lumi_slice a, const char* b)
{
    return lumi_slice_eq(a, lumi_slice_from_cstr(b));
}

static char lower_ascii(char c)
{
    if (c >= 'A' && c <= 'Z') return (char)(c - 'A' + 'a');
    return c;
}

lumi_bool lumi_slice_ieq_cstr(lumi_slice a, const char* b)
{
    lumi_u16 i;
    lumi_u16 n;
    n = lumi_cstr_len(b);
    if (a.len != n) return LUMI_FALSE;
    if (a.ptr == 0 || b == 0) return LUMI_FALSE;
    for (i = 0u; i < a.len; i = (lumi_u16)(i + 1u)) {
        if (lower_ascii(a.ptr[i]) != lower_ascii(b[i])) return LUMI_FALSE;
    }
    return LUMI_TRUE;
}

lumi_bool lumi_slice_starts_with_cstr(lumi_slice a, const char* b)
{
    lumi_u16 i;
    lumi_u16 n;
    n = lumi_cstr_len(b);
    if (a.len < n) return LUMI_FALSE;
    if (a.ptr == 0 || b == 0) return LUMI_FALSE;
    for (i = 0u; i < n; i = (lumi_u16)(i + 1u)) {
        if (a.ptr[i] != b[i]) return LUMI_FALSE;
    }
    return LUMI_TRUE;
}

void lumi_mem_zero(void* p, lumi_u32 n)
{
    unsigned char* q;
    lumi_u32 i;
    q = (unsigned char*)p;
    for (i = 0u; i < n; i = i + 1u) {
        q[i] = (unsigned char)0u;
    }
}

void lumi_mem_copy(void* dst, const void* src, lumi_u32 n)
{
    unsigned char* d;
    const unsigned char* s;
    lumi_u32 i;
    d = (unsigned char*)dst;
    s = (const unsigned char*)src;
    for (i = 0u; i < n; i = i + 1u) {
        d[i] = s[i];
    }
}

lumi_u32 lumi_parse_u32_slice(lumi_slice s, int* ok)
{
    lumi_u32 v;
    lumi_u16 i;
    v = 0u;
    if (ok != 0) *ok = 0;
    if (s.ptr == 0 || s.len == 0u) return 0u;
    for (i = 0u; i < s.len; i = (lumi_u16)(i + 1u)) {
        lumi_u32 d;
        char c;
        c = s.ptr[i];
        if (c < '0' || c > '9') return 0u;
        d = (lumi_u32)(c - '0');
        if (v > (0xFFFFFFFFUL - d) / 10u) return 0u;
        v = (lumi_u32)(v * 10u + d);
    }
    if (ok != 0) *ok = 1;
    return v;
}

lumi_i32 lumi_parse_i32_slice(lumi_slice s, int* ok)
{
    lumi_bool neg;
    lumi_slice body;
    lumi_u32 uv;
    int local_ok;
    neg = LUMI_FALSE;
    body = s;
    if (ok != 0) *ok = 0;
    if (s.ptr == 0 || s.len == 0u) return 0;
    if (s.ptr[0] == '-') {
        neg = LUMI_TRUE;
        body.ptr = s.ptr + 1;
        body.len = (lumi_u16)(s.len - 1u);
    }
    uv = lumi_parse_u32_slice(body, &local_ok);
    if (!local_ok) return 0;
    if (neg) {
        if (uv > 2147483648UL) return 0;
        if (ok != 0) *ok = 1;
        if (uv == 2147483648UL) return (lumi_i32)(-2147483647L - 1L);
        return (lumi_i32)(-(lumi_i32)uv);
    }
    if (uv > 2147483647UL) return 0;
    if (ok != 0) *ok = 1;
    return (lumi_i32)uv;
}

void lumi_u32_to_cstr(lumi_u32 v, char* out, lumi_u16 out_cap)
{
    char tmp[16];
    lumi_u16 n;
    lumi_u16 i;
    if (out_cap == 0u) return;
    n = 0u;
    if (v == 0u) {
        out[0] = '0';
        if (out_cap > 1u) out[1] = '\0';
        return;
    }
    while (v > 0u && n < (lumi_u16)sizeof(tmp)) {
        tmp[n] = (char)('0' + (char)(v % 10u));
        n = (lumi_u16)(n + 1u);
        v = v / 10u;
    }
    i = 0u;
    while (n > 0u && i < (lumi_u16)(out_cap - 1u)) {
        n = (lumi_u16)(n - 1u);
        out[i] = tmp[n];
        i = (lumi_u16)(i + 1u);
    }
    out[i] = '\0';
}

void lumi_i32_to_cstr(lumi_i32 v, char* out, lumi_u16 out_cap)
{
    lumi_u32 uv;
    if (out_cap == 0u) return;
    if (v < 0) {
        out[0] = '-';
        if (v == (lumi_i32)(-2147483647L - 1L)) {
            uv = 2147483648UL;
        } else {
            uv = (lumi_u32)(-v);
        }
        if (out_cap > 1u) lumi_u32_to_cstr(uv, out + 1, (lumi_u16)(out_cap - 1u));
        return;
    }
    lumi_u32_to_cstr((lumi_u32)v, out, out_cap);
}

int lumi_emit_cstr(lumi_emit_fn emit, void* user, const char* s)
{
    if (emit == 0) return LUMI_ERR_BAD_ARG;
    return emit(user, s, lumi_cstr_len32(s));
}

int lumi_emit_slice(lumi_emit_fn emit, void* user, lumi_slice s)
{
    if (emit == 0) return LUMI_ERR_BAD_ARG;
    if (s.ptr == 0 || s.len == 0u) return LUMI_OK;
    return emit(user, s.ptr, (lumi_u32)s.len);
}

int lumi_emit_nl(lumi_emit_fn emit, void* user)
{
    if (emit == 0) return LUMI_ERR_BAD_ARG;
    return emit(user, "\n", 1u);
}

int lumi_emit_indent(lumi_emit_fn emit, void* user, lumi_u16 depth)
{
    lumi_u16 i;
    if (emit == 0) return LUMI_ERR_BAD_ARG;
    for (i = 0u; i < depth; i = (lumi_u16)(i + 1u)) {
        emit(user, "    ", 4u);
    }
    return LUMI_OK;
}
