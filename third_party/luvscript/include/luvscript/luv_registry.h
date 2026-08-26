#ifndef LUV_REGISTRY_H
#define LUV_REGISTRY_H

#include "luv_arena.h"
#include "luv_value.h"

typedef luv_result (*luv_native_fn)(void* user, int argc, const luv_value* argv, luv_value* out);

LUV_BEGIN_DECLS

typedef enum luv_registry_kind {
  LUV_REG_COMMAND = 1,
  LUV_REG_FUNCTION,
  LUV_REG_TYPE
} luv_registry_kind;

typedef struct luv_registry_entry {
  luv_str name;
  luv_registry_kind kind;
  luv_native_fn fn;
  void* user;
  int index;
  luv_bool used;
} luv_registry_entry;

typedef struct luv_registry {
  luv_registry_entry* entries;
  int cap;
  int count;
} luv_registry;

LUV_API luv_result luv_registry_init(luv_registry* reg, luv_arena* arena, int cap);
LUV_API void luv_registry_clear(luv_registry* reg);
LUV_API luv_result luv_registry_register(luv_registry* reg, luv_str name, luv_registry_kind kind, luv_native_fn fn, void* user, int index);
LUV_API luv_result luv_registry_find(luv_registry* reg, luv_str name, luv_registry_kind kind, luv_registry_entry** out);
LUV_API luv_result luv_registry_call_kind(luv_registry* reg, luv_str name, luv_registry_kind kind, int argc, const luv_value* argv, luv_value* out);
LUV_API luv_result luv_registry_call(luv_registry* reg, luv_str name, int argc, const luv_value* argv, luv_value* out);

LUV_END_DECLS

#endif
