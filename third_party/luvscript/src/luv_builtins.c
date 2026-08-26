#include "luvscript/luv_builtins.h"
#include "luvscript/luv_util.h"

LUV_API luv_result luv_builtin_abs(void* user, int argc, const luv_value* argv, luv_value* out) {
  luv_value v;
  (void)user;
  if (out != LUV_NULL) *out = luv_val_none();
  if (argc < 1 || argv == LUV_NULL) return LUV_ERR_BAD_TYPE;
  v = argv[0];
  if (v.kind == LUV_VAL_INT) {
    if (out != LUV_NULL) *out = luv_val_int(v.as.i < 0 ? -v.as.i : v.as.i);
    return LUV_OK;
  }
  if (v.kind == LUV_VAL_FIXED) {
    if (out != LUV_NULL) *out = luv_val_fixed(v.as.fx < 0 ? -v.as.fx : v.as.fx);
    return LUV_OK;
  }
  return LUV_ERR_BAD_TYPE;
}

LUV_API luv_result luv_builtin_min(void* user, int argc, const luv_value* argv, luv_value* out) {
  luv_fixed a;
  luv_fixed b;
  luv_result r;
  (void)user;
  if (out != LUV_NULL) *out = luv_val_none();
  if (argc < 2 || argv == LUV_NULL) return LUV_ERR_BAD_TYPE;
  r = luv_value_to_fixed(argv[0], &a);
  if (r != LUV_OK) return r;
  r = luv_value_to_fixed(argv[1], &b);
  if (r != LUV_OK) return r;
  if (out != LUV_NULL) {
    if (argv[0].kind == LUV_VAL_FIXED || argv[1].kind == LUV_VAL_FIXED) *out = luv_val_fixed(a < b ? a : b);
    else *out = luv_val_int(a < b ? argv[0].as.i : argv[1].as.i);
  }
  return LUV_OK;
}

LUV_API luv_result luv_builtin_max(void* user, int argc, const luv_value* argv, luv_value* out) {
  luv_fixed a;
  luv_fixed b;
  luv_result r;
  (void)user;
  if (out != LUV_NULL) *out = luv_val_none();
  if (argc < 2 || argv == LUV_NULL) return LUV_ERR_BAD_TYPE;
  r = luv_value_to_fixed(argv[0], &a);
  if (r != LUV_OK) return r;
  r = luv_value_to_fixed(argv[1], &b);
  if (r != LUV_OK) return r;
  if (out != LUV_NULL) {
    if (argv[0].kind == LUV_VAL_FIXED || argv[1].kind == LUV_VAL_FIXED) *out = luv_val_fixed(a > b ? a : b);
    else *out = luv_val_int(a > b ? argv[0].as.i : argv[1].as.i);
  }
  return LUV_OK;
}

LUV_API luv_result luv_builtin_clamp(void* user, int argc, const luv_value* argv, luv_value* out) {
  luv_fixed v;
  luv_fixed lo;
  luv_fixed hi;
  luv_fixed rfx;
  luv_result r;
  (void)user;
  if (out != LUV_NULL) *out = luv_val_none();
  if (argc < 3 || argv == LUV_NULL) return LUV_ERR_BAD_TYPE;
  r = luv_value_to_fixed(argv[0], &v);
  if (r != LUV_OK) return r;
  r = luv_value_to_fixed(argv[1], &lo);
  if (r != LUV_OK) return r;
  r = luv_value_to_fixed(argv[2], &hi);
  if (r != LUV_OK) return r;
  rfx = v;
  if (rfx < lo) rfx = lo;
  if (rfx > hi) rfx = hi;
  if (out != LUV_NULL) *out = luv_val_fixed(rfx);
  return LUV_OK;
}

LUV_API luv_result luv_builtin_len(void* user, int argc, const luv_value* argv, luv_value* out) {
  (void)user;
  if (out != LUV_NULL) *out = luv_val_none();
  if (argc < 1 || argv == LUV_NULL) return LUV_ERR_BAD_TYPE;
  if (argv[0].kind != LUV_VAL_STR) return LUV_ERR_BAD_TYPE;
  if (out != LUV_NULL) *out = luv_val_int((luv_int)argv[0].as.s.len);
  return LUV_OK;
}

LUV_API luv_result luv_builtin_truthy(void* user, int argc, const luv_value* argv, luv_value* out) {
  (void)user;
  if (out != LUV_NULL) *out = luv_val_none();
  if (argc < 1 || argv == LUV_NULL) return LUV_ERR_BAD_TYPE;
  if (out != LUV_NULL) *out = luv_val_bool(luv_value_truthy(argv[0]));
  return LUV_OK;
}

LUV_API luv_result luv_builtin_type(void* user, int argc, const luv_value* argv, luv_value* out) {
  const char* name;
  (void)user;
  if (out != LUV_NULL) *out = luv_val_none();
  if (argc < 1 || argv == LUV_NULL) return LUV_ERR_BAD_TYPE;
  name = "none";
  switch (argv[0].kind) {
    case LUV_VAL_INT: name = "int"; break;
    case LUV_VAL_FIXED: name = "fixed"; break;
    case LUV_VAL_BOOL: name = "bool"; break;
    case LUV_VAL_STR: name = "str"; break;
    case LUV_VAL_NONE: name = "none"; break;
    default: name = "unknown"; break;
  }
  if (out != LUV_NULL) *out = luv_val_str(luv_str_lit(name));
  return LUV_OK;
}

LUV_API luv_result luv_builtin_fixed(void* user, int argc, const luv_value* argv, luv_value* out) {
  luv_fixed fx;
  luv_result r;
  (void)user;
  if (out != LUV_NULL) *out = luv_val_none();
  if (argc < 1 || argv == LUV_NULL) return LUV_ERR_BAD_TYPE;
  if (argv[0].kind == LUV_VAL_STR) {
    if (!luv_util_parse_fixed(argv[0].as.s, &fx)) return LUV_ERR_BAD_TYPE;
    if (out != LUV_NULL) *out = luv_val_fixed(fx);
    return LUV_OK;
  }
  r = luv_value_to_fixed(argv[0], &fx);
  if (r != LUV_OK) return r;
  if (out != LUV_NULL) *out = luv_val_fixed(fx);
  return LUV_OK;
}

LUV_API luv_result luv_builtin_int(void* user, int argc, const luv_value* argv, luv_value* out) {
  luv_int v;
  luv_result r;
  (void)user;
  if (out != LUV_NULL) *out = luv_val_none();
  if (argc < 1 || argv == LUV_NULL) return LUV_ERR_BAD_TYPE;
  if (argv[0].kind == LUV_VAL_STR) {
    if (!luv_util_parse_int(argv[0].as.s, &v)) return LUV_ERR_BAD_TYPE;
    if (out != LUV_NULL) *out = luv_val_int(v);
    return LUV_OK;
  }
  r = luv_value_to_int(argv[0], &v);
  if (r != LUV_OK) return r;
  if (out != LUV_NULL) *out = luv_val_int(v);
  return LUV_OK;
}

LUV_API luv_result luv_builtin_trace(void* user, int argc, const luv_value* argv, luv_value* out) {
  luv_runtime* rt;
  luv_str msg;
  rt = (luv_runtime*)user;
  if (out != LUV_NULL) *out = luv_val_none();
  if (argc > 0 && argv != LUV_NULL && argv[0].kind == LUV_VAL_STR) msg = argv[0].as.s;
  else msg = luv_str_lit("trace");
  luv_runtime_log(rt, 0, msg);
  return LUV_OK;
}

LUV_API luv_result luv_builtin_print(void* user, int argc, const luv_value* argv, luv_value* out) {
  return luv_builtin_trace(user, argc, argv, out);
}

static const luv_builtin_desc luv_builtin_table[] = {
  { "abs", luv_builtin_abs, 1, 1 },
  { "min", luv_builtin_min, 2, 2 },
  { "max", luv_builtin_max, 2, 2 },
  { "clamp", luv_builtin_clamp, 3, 3 },
  { "len", luv_builtin_len, 1, 1 },
  { "truthy", luv_builtin_truthy, 1, 1 },
  { "type", luv_builtin_type, 1, 1 },
  { "fixed", luv_builtin_fixed, 1, 1 },
  { "int", luv_builtin_int, 1, 1 },
  { "trace", luv_builtin_trace, 0, 1 },
  { "print", luv_builtin_print, 0, 1 }
};

LUV_API int luv_builtins_count(void) {
  return (int)(sizeof(luv_builtin_table) / sizeof(luv_builtin_table[0]));
}

LUV_API const luv_builtin_desc* luv_builtins_get(int index) {
  if (index < 0 || index >= luv_builtins_count()) return LUV_NULL;
  return &luv_builtin_table[index];
}

LUV_API luv_result luv_builtins_install(luv_runtime* rt) {
  int i;
  luv_result r;
  const luv_builtin_desc* d;
  if (rt == LUV_NULL) return LUV_ERR_RUNTIME;
  for (i = 0; i < luv_builtins_count(); i++) {
    d = luv_builtins_get(i);
    r = luv_registry_register(&rt->registry, luv_str_lit(d->name), LUV_REG_COMMAND, d->fn, rt, 0);
    if (r != LUV_OK) return r;
  }
  return LUV_OK;
}
