#include "luvscript/luv_symtab.h"

static int sym_slot(luv_symtab* st, luv_str name, luv_bool* found) {
  luv_u32 h;
  int i;
  int first;
  h = luv_hash_fnv1a(name);
  first = (int)(h % (luv_u32)st->cap);
  for (i = 0; i < st->cap; i++) {
    int idx;
    idx = (first + i) % st->cap;
    if (!st->entries[idx].used) {
      *found = LUV_FALSE;
      return idx;
    }
    if (luv_str_eq(st->entries[idx].name, name)) {
      *found = LUV_TRUE;
      return idx;
    }
  }
  *found = LUV_FALSE;
  return -1;
}

LUV_API luv_result luv_symtab_init(luv_symtab* st, luv_arena* arena, int cap) {
  if (st == LUV_NULL || arena == LUV_NULL) return LUV_ERR_RUNTIME;
  if (cap <= 0) cap = LUV_DEFAULT_VAR_CAP;
  st->entries = (luv_sym_entry*)luv_arena_alloc_zero(arena, (luv_size)sizeof(luv_sym_entry) * (luv_size)cap, (luv_size)sizeof(void*));
  if (st->entries == LUV_NULL) return LUV_ERR_OOM;
  st->cap = cap;
  st->count = 0;
  return LUV_OK;
}

LUV_API void luv_symtab_clear(luv_symtab* st) {
  if (st == LUV_NULL || st->entries == LUV_NULL) return;
  luv_memzero(st->entries, (luv_size)sizeof(luv_sym_entry) * (luv_size)st->cap);
  st->count = 0;
}

LUV_API luv_result luv_symtab_put(luv_symtab* st, luv_str name, luv_sym_kind kind, luv_value value, int index) {
  luv_bool found;
  int idx;
  if (st == LUV_NULL || st->entries == LUV_NULL) return LUV_ERR_RUNTIME;
  idx = sym_slot(st, name, &found);
  if (idx < 0) return LUV_ERR_LIMIT;
  if (!found && st->count >= st->cap) return LUV_ERR_LIMIT;
  st->entries[idx].used = LUV_TRUE;
  st->entries[idx].name = name;
  st->entries[idx].kind = kind;
  st->entries[idx].value = value;
  st->entries[idx].index = index;
  if (!found) st->count++;
  return LUV_OK;
}

LUV_API luv_result luv_symtab_get(luv_symtab* st, luv_str name, luv_sym_entry** out) {
  luv_bool found;
  int idx;
  if (out != LUV_NULL) *out = LUV_NULL;
  if (st == LUV_NULL || st->entries == LUV_NULL) return LUV_ERR_RUNTIME;
  idx = sym_slot(st, name, &found);
  if (idx < 0 || !found) return LUV_ERR_NOT_FOUND;
  if (out != LUV_NULL) *out = &st->entries[idx];
  return LUV_OK;
}

LUV_API luv_result luv_symtab_set_value(luv_symtab* st, luv_str name, luv_value value) {
  return luv_symtab_put(st, name, LUV_SYM_VAR, value, -1);
}

LUV_API luv_result luv_symtab_get_value(luv_symtab* st, luv_str name, luv_value* out) {
  luv_sym_entry* e;
  luv_result r;
  if (out != LUV_NULL) *out = luv_val_none();
  r = luv_symtab_get(st, name, &e);
  if (r != LUV_OK) return r;
  if (out != LUV_NULL) *out = e->value;
  return LUV_OK;
}
