#include "luvscript/luv_registry.h"

static int reg_slot(luv_registry* reg, luv_str name, luv_registry_kind kind, luv_bool* found) {
  luv_u32 h;
  int first;
  int i;
  h = luv_hash_fnv1a(name) ^ (luv_u32)kind;
  first = (int)(h % (luv_u32)reg->cap);
  for (i = 0; i < reg->cap; i++) {
    int idx;
    idx = (first + i) % reg->cap;
    if (!reg->entries[idx].used) {
      *found = LUV_FALSE;
      return idx;
    }
    if (reg->entries[idx].kind == kind && luv_str_eq(reg->entries[idx].name, name)) {
      *found = LUV_TRUE;
      return idx;
    }
  }
  *found = LUV_FALSE;
  return -1;
}

LUV_API luv_result luv_registry_init(luv_registry* reg, luv_arena* arena, int cap) {
  if (reg == LUV_NULL || arena == LUV_NULL) return LUV_ERR_RUNTIME;
  if (cap <= 0) cap = LUV_DEFAULT_REGISTRY_CAP;
  reg->entries = (luv_registry_entry*)luv_arena_alloc_zero(arena, (luv_size)sizeof(luv_registry_entry) * (luv_size)cap, (luv_size)sizeof(void*));
  if (reg->entries == LUV_NULL) return LUV_ERR_OOM;
  reg->cap = cap;
  reg->count = 0;
  return LUV_OK;
}

LUV_API void luv_registry_clear(luv_registry* reg) {
  if (reg == LUV_NULL || reg->entries == LUV_NULL) return;
  luv_memzero(reg->entries, (luv_size)sizeof(luv_registry_entry) * (luv_size)reg->cap);
  reg->count = 0;
}

LUV_API luv_result luv_registry_register(luv_registry* reg, luv_str name, luv_registry_kind kind, luv_native_fn fn, void* user, int index) {
  luv_bool found;
  int idx;
  if (reg == LUV_NULL || reg->entries == LUV_NULL) return LUV_ERR_RUNTIME;
  idx = reg_slot(reg, name, kind, &found);
  if (idx < 0) return LUV_ERR_LIMIT;
  if (!found && reg->count >= reg->cap) return LUV_ERR_LIMIT;
  reg->entries[idx].used = LUV_TRUE;
  reg->entries[idx].name = name;
  reg->entries[idx].kind = kind;
  reg->entries[idx].fn = fn;
  reg->entries[idx].user = user;
  reg->entries[idx].index = index;
  if (!found) reg->count++;
  return LUV_OK;
}

LUV_API luv_result luv_registry_find(luv_registry* reg, luv_str name, luv_registry_kind kind, luv_registry_entry** out) {
  luv_bool found;
  int idx;
  if (out != LUV_NULL) *out = LUV_NULL;
  if (reg == LUV_NULL || reg->entries == LUV_NULL) return LUV_ERR_RUNTIME;
  idx = reg_slot(reg, name, kind, &found);
  if (idx < 0 || !found) return LUV_ERR_NOT_FOUND;
  if (out != LUV_NULL) *out = &reg->entries[idx];
  return LUV_OK;
}

LUV_API luv_result luv_registry_call_kind(luv_registry* reg, luv_str name, luv_registry_kind kind, int argc, const luv_value* argv, luv_value* out) {
  luv_registry_entry* e;
  luv_result r;
  if (out != LUV_NULL) *out = luv_val_none();
  r = luv_registry_find(reg, name, kind, &e);
  if (r != LUV_OK) return r;
  if (e->fn == LUV_NULL) return LUV_ERR_UNSUPPORTED;
  return e->fn(e->user, argc, argv, out);
}

LUV_API luv_result luv_registry_call(luv_registry* reg, luv_str name, int argc, const luv_value* argv, luv_value* out) {
  luv_result r;
  if (out != LUV_NULL) *out = luv_val_none();
  r = luv_registry_call_kind(reg, name, LUV_REG_COMMAND, argc, argv, out);
  if (r == LUV_ERR_NOT_FOUND) r = luv_registry_call_kind(reg, name, LUV_REG_FUNCTION, argc, argv, out);
  return r;
}
