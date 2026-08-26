#include "luvscript/luv_polysym.h"

LUV_API luv_result luv_polysym_init(luv_polysym* ps, luv_arena* arena, int cap) {
  if (ps == LUV_NULL || arena == LUV_NULL) return LUV_ERR_RUNTIME;
  if (cap <= 0) cap = 64;
  ps->entries = (luv_polysym_entry*)luv_arena_alloc_zero(arena, (luv_size)sizeof(luv_polysym_entry) * (luv_size)cap, (luv_size)sizeof(void*));
  if (ps->entries == LUV_NULL) return LUV_ERR_OOM;
  ps->cap = cap;
  ps->count = 0;
  return LUV_OK;
}

LUV_API void luv_polysym_clear(luv_polysym* ps) {
  if (ps == LUV_NULL || ps->entries == LUV_NULL) return;
  luv_memzero(ps->entries, (luv_size)sizeof(luv_polysym_entry) * (luv_size)ps->cap);
  ps->count = 0;
}

LUV_API luv_result luv_polysym_put(luv_polysym* ps, luv_str name, luv_type_id in_type, luv_type_id out_type, int index) {
  int i;
  if (ps == LUV_NULL || ps->entries == LUV_NULL) return LUV_ERR_RUNTIME;
  for (i = 0; i < ps->cap; i++) {
    if (ps->entries[i].used && luv_str_eq(ps->entries[i].name, name) && ps->entries[i].input_type == in_type) {
      ps->entries[i].output_type = out_type;
      ps->entries[i].index = index;
      return LUV_OK;
    }
  }
  if (ps->count >= ps->cap) return LUV_ERR_LIMIT;
  for (i = 0; i < ps->cap; i++) {
    if (!ps->entries[i].used) {
      ps->entries[i].used = LUV_TRUE;
      ps->entries[i].name = name;
      ps->entries[i].input_type = in_type;
      ps->entries[i].output_type = out_type;
      ps->entries[i].index = index;
      ps->count++;
      return LUV_OK;
    }
  }
  return LUV_ERR_LIMIT;
}

LUV_API luv_result luv_polysym_find(luv_polysym* ps, luv_str name, luv_type_id in_type, luv_polysym_entry** out) {
  int i;
  if (out != LUV_NULL) *out = LUV_NULL;
  if (ps == LUV_NULL || ps->entries == LUV_NULL) return LUV_ERR_RUNTIME;
  for (i = 0; i < ps->cap; i++) {
    if (ps->entries[i].used && luv_str_eq(ps->entries[i].name, name) && ps->entries[i].input_type == in_type) {
      if (out != LUV_NULL) *out = &ps->entries[i];
      return LUV_OK;
    }
  }
  return LUV_ERR_NOT_FOUND;
}
