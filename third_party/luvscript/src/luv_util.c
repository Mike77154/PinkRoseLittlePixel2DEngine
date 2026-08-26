#include "luvscript/luv_util.h"

static luv_bool util_is_sign(luv_u8 c) {
  return (luv_bool)(c == (luv_u8)'-' || c == (luv_u8)'+');
}

LUV_API luv_bool luv_util_str_has_prefix(luv_str s, luv_str prefix) {
  if (prefix.len > s.len) return LUV_FALSE;
  if (prefix.len == 0) return LUV_TRUE;
  if (s.ptr == LUV_NULL || prefix.ptr == LUV_NULL) return LUV_FALSE;
  return luv_memeq(s.ptr, prefix.ptr, prefix.len);
}

LUV_API luv_bool luv_util_str_has_suffix(luv_str s, luv_str suffix) {
  if (suffix.len > s.len) return LUV_FALSE;
  if (suffix.len == 0) return LUV_TRUE;
  if (s.ptr == LUV_NULL || suffix.ptr == LUV_NULL) return LUV_FALSE;
  return luv_memeq(s.ptr + (s.len - suffix.len), suffix.ptr, suffix.len);
}

LUV_API luv_result luv_util_parse_int(luv_str s, luv_int* out) {
  luv_size i;
  luv_int v;
  luv_bool neg;
  luv_bool any;
  if (out != LUV_NULL) *out = 0;
  if (s.ptr == LUV_NULL || s.len == 0) return LUV_ERR_BAD_TYPE;
  i = 0;
  v = 0;
  neg = LUV_FALSE;
  any = LUV_FALSE;
  if (util_is_sign((luv_u8)s.ptr[i])) {
    neg = (luv_bool)(s.ptr[i] == '-');
    i++;
  }
  while (i < s.len) {
    luv_u8 c;
    c = (luv_u8)s.ptr[i];
    if (!luv_ascii_is_digit(c)) return LUV_ERR_BAD_TYPE;
    v = (luv_int)(v * 10 + (luv_int)(c - (luv_u8)'0'));
    any = LUV_TRUE;
    i++;
  }
  if (!any) return LUV_ERR_BAD_TYPE;
  if (out != LUV_NULL) *out = neg ? (luv_int)-v : v;
  return LUV_OK;
}

LUV_API luv_result luv_util_parse_fixed(luv_str s, luv_fixed* out) {
  luv_size i;
  luv_int whole;
  luv_int frac;
  luv_int scale;
  luv_bool neg;
  luv_bool any;
  luv_bool after_dot;
  if (out != LUV_NULL) *out = 0;
  if (s.ptr == LUV_NULL || s.len == 0) return LUV_ERR_BAD_TYPE;
  i = 0;
  whole = 0;
  frac = 0;
  scale = 1;
  neg = LUV_FALSE;
  any = LUV_FALSE;
  after_dot = LUV_FALSE;
  if (util_is_sign((luv_u8)s.ptr[i])) {
    neg = (luv_bool)(s.ptr[i] == '-');
    i++;
  }
  while (i < s.len) {
    luv_u8 c;
    c = (luv_u8)s.ptr[i];
    if (c == (luv_u8)'.' && !after_dot) {
      after_dot = LUV_TRUE;
      i++;
      continue;
    }
    if (!luv_ascii_is_digit(c)) return LUV_ERR_BAD_TYPE;
    if (after_dot) {
      if (scale < 1000000L) {
        frac = (luv_int)(frac * 10 + (luv_int)(c - (luv_u8)'0'));
        scale = (luv_int)(scale * 10);
      }
    } else {
      whole = (luv_int)(whole * 10 + (luv_int)(c - (luv_u8)'0'));
    }
    any = LUV_TRUE;
    i++;
  }
  if (!any) return LUV_ERR_BAD_TYPE;
  if (out != LUV_NULL) *out = luv_fixed_from_parts(whole, frac, scale, neg);
  return LUV_OK;
}

LUV_API luv_size luv_util_int_to_cstr(luv_int value, char* out, luv_size cap) {
  char tmp[32];
  luv_size n;
  luv_size i;
  luv_bool neg;
  luv_int v;
  if (out == LUV_NULL || cap == 0) return 0;
  neg = (luv_bool)(value < 0);
  v = neg ? (luv_int)-value : value;
  n = 0;
  if (v == 0) tmp[n++] = '0';
  while (v > 0 && n < (luv_size)sizeof(tmp)) {
    tmp[n++] = (char)('0' + (int)(v % 10));
    v = (luv_int)(v / 10);
  }
  i = 0;
  if (neg && i + 1 < cap) out[i++] = '-';
  while (n > 0 && i + 1 < cap) out[i++] = tmp[--n];
  out[i] = '\0';
  return i;
}

LUV_API luv_size luv_util_fixed_to_cstr(luv_fixed value, int decimals, char* out, luv_size cap) {
  luv_fixed raw;
  luv_int whole;
  luv_int frac;
  luv_int scale;
  luv_size n;
  int i;
  if (out == LUV_NULL || cap == 0) return 0;
  if (decimals < 0) decimals = 0;
  if (decimals > 6) decimals = 6;
  n = 0;
  raw = value;
  if (raw < 0) {
    if (n + 1 < cap) out[n++] = '-';
    raw = (luv_fixed)-raw;
  }
  whole = (luv_int)(raw >> LUV_FIXED_SHIFT);
  n += luv_util_int_to_cstr(whole, out + n, cap > n ? cap - n : 0);
  if (decimals > 0 && n + 1 < cap) {
    out[n++] = '.';
    scale = 1;
    for (i = 0; i < decimals; i++) scale = (luv_int)(scale * 10);
    frac = (luv_int)(((raw & (LUV_FIXED_ONE - 1)) * (luv_fixed)scale) / LUV_FIXED_ONE);
    for (i = decimals - 1; i >= 0 && n + 1 < cap; i--) {
      luv_int div;
      luv_int digit;
      int j;
      div = 1;
      for (j = 0; j < i; j++) div = (luv_int)(div * 10);
      digit = (luv_int)((frac / div) % 10);
      out[n++] = (char)('0' + (int)digit);
    }
  }
  if (n < cap) out[n] = '\0';
  else out[cap - 1] = '\0';
  return n;
}

LUV_API luv_type_id luv_util_value_type(luv_value value) {
  switch (value.kind) {
    case LUV_VAL_INT: return LUV_TYPE_INT;
    case LUV_VAL_FIXED: return LUV_TYPE_FIXED;
    case LUV_VAL_BOOL: return LUV_TYPE_BOOL;
    case LUV_VAL_STR: return LUV_TYPE_STR;
    default: break;
  }
  return LUV_TYPE_NONE;
}

LUV_API luv_str luv_util_value_type_name(luv_value value) {
  switch (value.kind) {
    case LUV_VAL_INT: return luv_str_lit("int");
    case LUV_VAL_FIXED: return luv_str_lit("fixed");
    case LUV_VAL_BOOL: return luv_str_lit("bool");
    case LUV_VAL_STR: return luv_str_lit("str");
    default: break;
  }
  return luv_str_lit("none");
}
