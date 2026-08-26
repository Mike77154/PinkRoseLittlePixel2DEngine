#include "luvscript/luv_common.h"

LUV_API luv_size luv_strlen(const char* s) {
  luv_size n;
  n = 0;
  if (s == LUV_NULL) return 0;
  while (s[n] != '\0') n++;
  return n;
}

LUV_API void luv_memcpy(void* dst, const void* src, luv_size n) {
  luv_u8* d;
  const luv_u8* s;
  luv_size i;
  d = (luv_u8*)dst;
  s = (const luv_u8*)src;
  for (i = 0; i < n; i++) d[i] = s[i];
}

LUV_API void luv_memzero(void* dst, luv_size n) {
  luv_u8* d;
  luv_size i;
  d = (luv_u8*)dst;
  for (i = 0; i < n; i++) d[i] = (luv_u8)0;
}

LUV_API luv_bool luv_memeq(const void* a, const void* b, luv_size n) {
  const luv_u8* pa;
  const luv_u8* pb;
  luv_size i;
  pa = (const luv_u8*)a;
  pb = (const luv_u8*)b;
  for (i = 0; i < n; i++) {
    if (pa[i] != pb[i]) return LUV_FALSE;
  }
  return LUV_TRUE;
}

LUV_API luv_str luv_str_make(const char* ptr, luv_size len) {
  luv_str s;
  s.ptr = ptr;
  s.len = len;
  return s;
}

LUV_API luv_str luv_str_lit(const char* s) {
  return luv_str_make(s, luv_strlen(s));
}

LUV_API luv_bool luv_str_eq(luv_str a, luv_str b) {
  if (a.len != b.len) return LUV_FALSE;
  if (a.len == 0) return LUV_TRUE;
  if (a.ptr == LUV_NULL || b.ptr == LUV_NULL) return LUV_FALSE;
  return luv_memeq(a.ptr, b.ptr, a.len);
}

LUV_API luv_bool luv_str_eq_c(luv_str a, const char* b) {
  luv_str bs;
  bs = luv_str_lit(b);
  return luv_str_eq(a, bs);
}

LUV_API luv_u8 luv_ascii_lower(luv_u8 c) {
  if (c >= (luv_u8)'A' && c <= (luv_u8)'Z') return (luv_u8)(c + ((luv_u8)'a' - (luv_u8)'A'));
  return c;
}

LUV_API luv_bool luv_str_eq_ci(luv_str a, const char* b) {
  luv_size i;
  luv_size n;
  if (b == LUV_NULL) return LUV_FALSE;
  n = luv_strlen(b);
  if (a.len != n) return LUV_FALSE;
  if (a.ptr == LUV_NULL && n > 0) return LUV_FALSE;
  for (i = 0; i < n; i++) {
    if (luv_ascii_lower((luv_u8)a.ptr[i]) != luv_ascii_lower((luv_u8)b[i])) return LUV_FALSE;
  }
  return LUV_TRUE;
}

LUV_API luv_u32 luv_hash_fnv1a(luv_str s) {
  luv_u32 h;
  luv_size i;
  h = (luv_u32)2166136261UL;
  for (i = 0; i < s.len; i++) {
    h ^= (luv_u32)luv_ascii_lower((luv_u8)s.ptr[i]);
    h *= (luv_u32)16777619UL;
  }
  return h;
}

LUV_API luv_bool luv_ascii_is_space(luv_u8 c) {
  return (luv_bool)(c == (luv_u8)' ' || c == (luv_u8)'\t' || c == (luv_u8)'\r');
}

LUV_API luv_bool luv_ascii_is_nl(luv_u8 c) {
  return (luv_bool)(c == (luv_u8)'\n');
}

LUV_API luv_bool luv_ascii_is_alpha(luv_u8 c) {
  return (luv_bool)((c >= (luv_u8)'a' && c <= (luv_u8)'z') || (c >= (luv_u8)'A' && c <= (luv_u8)'Z') || c == (luv_u8)'_');
}

LUV_API luv_bool luv_ascii_is_digit(luv_u8 c) {
  return (luv_bool)(c >= (luv_u8)'0' && c <= (luv_u8)'9');
}

LUV_API luv_bool luv_ascii_is_alnum(luv_u8 c) {
  return (luv_bool)(luv_ascii_is_alpha(c) || luv_ascii_is_digit(c));
}

LUV_API luv_size luv_align_forward(luv_size value, luv_size align) {
  luv_size mask;
  if (align <= 1) return value;
  mask = align - 1;
  return (value + mask) & ~mask;
}

LUV_API luv_result luv_write_cstr(luv_result (*write)(void*, const char*, luv_size), void* user, const char* s) {
  if (write == LUV_NULL) return LUV_ERR_UNSUPPORTED;
  return write(user, s, luv_strlen(s));
}
