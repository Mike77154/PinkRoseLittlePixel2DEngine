#ifndef LUV_STORE_H
#define LUV_STORE_H

#include "luv_arena.h"
#include "luv_value.h"

LUV_BEGIN_DECLS

typedef struct luv_store_entry {
  luv_str key;
  luv_value value;
  luv_bool used;
} luv_store_entry;

typedef struct luv_store {
  luv_store_entry* entries;
  int cap;
  int count;
} luv_store;

LUV_API luv_result luv_store_init(luv_store* store, luv_arena* arena, int cap);
LUV_API void luv_store_clear(luv_store* store);
LUV_API luv_result luv_store_set(luv_store* store, luv_str key, luv_value value);
LUV_API luv_result luv_store_get(luv_store* store, luv_str key, luv_value* out);
LUV_API luv_bool luv_store_has(luv_store* store, luv_str key);

LUV_END_DECLS

#endif
