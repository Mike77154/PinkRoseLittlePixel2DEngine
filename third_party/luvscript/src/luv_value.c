#include "luvscript/luv_value.h"

LUV_API luv_value luv_val_none(void) {
  luv_value v;
  v.kind = LUV_VAL_NONE;
  v.as.i = 0;
  return v;
}

LUV_API luv_value luv_val_int(luv_int x) {
  luv_value v;
  v.kind = LUV_VAL_INT;
  v.as.i = x;
  return v;
}

LUV_API luv_value luv_val_fixed(luv_fixed x) {
  luv_value v;
  v.kind = LUV_VAL_FIXED;
  v.as.fx = x;
  return v;
}

LUV_API luv_value luv_val_bool(luv_bool b) {
  luv_value v;
  v.kind = LUV_VAL_BOOL;
  v.as.b = b ? LUV_TRUE : LUV_FALSE;
  return v;
}

LUV_API luv_value luv_val_str(luv_str s) {
  luv_value v;
  v.kind = LUV_VAL_STR;
  v.as.s = s;
  return v;
}

LUV_API luv_bool luv_value_truthy(luv_value v) {
  switch (v.kind) {
    case LUV_VAL_BOOL: return v.as.b;
    case LUV_VAL_INT: return (luv_bool)(v.as.i != 0);
    case LUV_VAL_FIXED: return (luv_bool)(v.as.fx != 0);
    case LUV_VAL_STR: return (luv_bool)(v.as.s.len != 0);
    default: break;
  }
  return LUV_FALSE;
}

LUV_API luv_result luv_value_to_int(luv_value v, luv_int* out) {
  if (out == LUV_NULL) return LUV_ERR_RUNTIME;
  if (v.kind == LUV_VAL_NONE) {
    *out = 0;
    return LUV_OK;
  }
  if (v.kind == LUV_VAL_INT) {
    *out = v.as.i;
    return LUV_OK;
  }
  if (v.kind == LUV_VAL_FIXED) {
    *out = luv_fixed_to_int(v.as.fx);
    return LUV_OK;
  }
  if (v.kind == LUV_VAL_BOOL) {
    *out = v.as.b ? 1 : 0;
    return LUV_OK;
  }
  return LUV_ERR_BAD_TYPE;
}

LUV_API luv_result luv_value_to_fixed(luv_value v, luv_fixed* out) {
  if (out == LUV_NULL) return LUV_ERR_RUNTIME;
  if (v.kind == LUV_VAL_NONE) {
    *out = 0;
    return LUV_OK;
  }
  if (v.kind == LUV_VAL_FIXED) {
    *out = v.as.fx;
    return LUV_OK;
  }
  if (v.kind == LUV_VAL_INT) {
    *out = luv_fixed_from_int(v.as.i);
    return LUV_OK;
  }
  if (v.kind == LUV_VAL_BOOL) {
    *out = luv_fixed_from_int(v.as.b ? 1 : 0);
    return LUV_OK;
  }
  return LUV_ERR_BAD_TYPE;
}

LUV_API luv_bool luv_value_eq(luv_value a, luv_value b) {
  luv_fixed af;
  luv_fixed bf;
  if (a.kind == LUV_VAL_NONE || b.kind == LUV_VAL_NONE) return (luv_bool)(a.kind == b.kind);
  if ((a.kind == LUV_VAL_INT || a.kind == LUV_VAL_FIXED || a.kind == LUV_VAL_BOOL) &&
      (b.kind == LUV_VAL_INT || b.kind == LUV_VAL_FIXED || b.kind == LUV_VAL_BOOL)) {
    if (luv_value_to_fixed(a, &af) != LUV_OK) return LUV_FALSE;
    if (luv_value_to_fixed(b, &bf) != LUV_OK) return LUV_FALSE;
    return (luv_bool)(af == bf);
  }
  if (a.kind == LUV_VAL_STR && b.kind == LUV_VAL_STR) return luv_str_eq(a.as.s, b.as.s);
  return LUV_FALSE;
}
