#include "luvscript/luv_runtime.h"

LUV_API luv_result luv_runtime_init(luv_runtime* rt, luv_arena* arena, int var_cap, int registry_cap, luv_host host) {
  luv_result r;
  if (rt == LUV_NULL || arena == LUV_NULL) return LUV_ERR_RUNTIME;
  luv_memzero(rt, (luv_size)sizeof(luv_runtime));
  rt->host = host;
  r = luv_symtab_init(&rt->vars, arena, var_cap > 0 ? var_cap : LUV_DEFAULT_VAR_CAP);
  if (r != LUV_OK) return r;
  r = luv_registry_init(&rt->registry, arena, registry_cap > 0 ? registry_cap : LUV_DEFAULT_REGISTRY_CAP);
  return r;
}

LUV_API void luv_runtime_clear_vars(luv_runtime* rt) {
  if (rt != LUV_NULL) luv_symtab_clear(&rt->vars);
}

LUV_API luv_result luv_runtime_get(luv_runtime* rt, luv_str name, luv_value* out) {
  luv_result r;
  if (out != LUV_NULL) *out = luv_val_none();
  if (rt == LUV_NULL) return LUV_ERR_RUNTIME;
  r = luv_symtab_get_value(&rt->vars, name, out);
  if (r == LUV_ERR_NOT_FOUND && rt->host.persist_get != LUV_NULL) {
    return rt->host.persist_get(rt->host.user, name, out);
  }
  return r;
}

LUV_API luv_result luv_runtime_set(luv_runtime* rt, luv_str name, luv_value value) {
  if (rt == LUV_NULL) return LUV_ERR_RUNTIME;
  return luv_symtab_set_value(&rt->vars, name, value);
}

LUV_API luv_result luv_runtime_persist(luv_runtime* rt, luv_str name, luv_value value) {
  luv_result r;
  if (rt == LUV_NULL) return LUV_ERR_RUNTIME;
  r = luv_runtime_set(rt, name, value);
  if (r != LUV_OK) return r;
  if (rt->host.persist_set != LUV_NULL) return rt->host.persist_set(rt->host.user, name, value);
  return LUV_OK;
}

LUV_API luv_result luv_runtime_command(luv_runtime* rt, luv_str name, int argc, const luv_value* argv, luv_value* out) {
  luv_result r;
  if (out != LUV_NULL) *out = luv_val_none();
  if (rt == LUV_NULL) return LUV_ERR_RUNTIME;
  r = luv_registry_call(&rt->registry, name, argc, argv, out);
  if (r == LUV_OK) return r;
  if (rt->host.on_command != LUV_NULL) return rt->host.on_command(rt->host.user, name, argc, argv, out);
  return r == LUV_ERR_NOT_FOUND ? LUV_ERR_UNSUPPORTED : r;
}

LUV_API luv_result luv_runtime_input(luv_runtime* rt, luv_str name, luv_str type, luv_value* out) {
  if (out != LUV_NULL) *out = luv_val_none();
  if (rt == LUV_NULL) return LUV_ERR_RUNTIME;
  if (rt->host.on_input == LUV_NULL) return LUV_ERR_UNSUPPORTED;
  return rt->host.on_input(rt->host.user, name, type, out);
}

LUV_API void luv_runtime_log(luv_runtime* rt, int level, luv_str msg) {
  if (rt != LUV_NULL && rt->host.log != LUV_NULL) rt->host.log(rt->host.user, level, msg);
}
