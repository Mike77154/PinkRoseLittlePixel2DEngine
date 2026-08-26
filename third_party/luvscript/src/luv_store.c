#include "luvscript/luv_store.h"

static int store_slot(luv_store* store, luv_str key, luv_bool* found) {
  luv_u32 h;
  int first;
  int i;
  h = luv_hash_fnv1a(key);
  first = (int)(h % (luv_u32)store->cap);
  for (i = 0; i < store->cap; i++) {
    int idx;
    idx = (first + i) % store->cap;
    if (!store->entries[idx].used) {
      *found = LUV_FALSE;
      return idx;
    }
    if (luv_str_eq(store->entries[idx].key, key)) {
      *found = LUV_TRUE;
      return idx;
    }
  }
  *found = LUV_FALSE;
  return -1;
}

LUV_API luv_result luv_store_init(luv_store* store, luv_arena* arena, int cap) {
  if (store == LUV_NULL || arena == LUV_NULL) return LUV_ERR_RUNTIME;
  if (cap <= 0) cap = LUV_DEFAULT_VAR_CAP;
  store->entries = (luv_store_entry*)luv_arena_alloc_zero(arena, (luv_size)sizeof(luv_store_entry) * (luv_size)cap, (luv_size)sizeof(void*));
  if (store->entries == LUV_NULL) return LUV_ERR_OOM;
  store->cap = cap;
  store->count = 0;
  return LUV_OK;
}

LUV_API void luv_store_clear(luv_store* store) {
  if (store == LUV_NULL || store->entries == LUV_NULL) return;
  luv_memzero(store->entries, (luv_size)sizeof(luv_store_entry) * (luv_size)store->cap);
  store->count = 0;
}

LUV_API luv_result luv_store_set(luv_store* store, luv_str key, luv_value value) {
  int idx;
  luv_bool found;
  if (store == LUV_NULL || store->entries == LUV_NULL) return LUV_ERR_RUNTIME;
  idx = store_slot(store, key, &found);
  if (idx < 0) return LUV_ERR_LIMIT;
  if (!found && store->count >= store->cap) return LUV_ERR_LIMIT;
  store->entries[idx].used = LUV_TRUE;
  store->entries[idx].key = key;
  store->entries[idx].value = value;
  if (!found) store->count++;
  return LUV_OK;
}

LUV_API luv_result luv_store_get(luv_store* store, luv_str key, luv_value* out) {
  int idx;
  luv_bool found;
  if (out != LUV_NULL) *out = luv_val_none();
  if (store == LUV_NULL || store->entries == LUV_NULL) return LUV_ERR_RUNTIME;
  idx = store_slot(store, key, &found);
  if (idx < 0 || !found) return LUV_ERR_NOT_FOUND;
  if (out != LUV_NULL) *out = store->entries[idx].value;
  return LUV_OK;
}

LUV_API luv_bool luv_store_has(luv_store* store, luv_str key) {
  luv_value ignored;
  return (luv_bool)(luv_store_get(store, key, &ignored) == LUV_OK);
}
