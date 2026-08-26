#ifndef LUV_RUNTIME_H
#define LUV_RUNTIME_H

#include "luv_api.h"
#include "luv_registry.h"
#include "luv_symtab.h"

LUV_BEGIN_DECLS

typedef struct luv_runtime {
  luv_host host;
  luv_symtab vars;
  luv_registry registry;
} luv_runtime;

LUV_API luv_result luv_runtime_init(luv_runtime* rt, luv_arena* arena, int var_cap, int registry_cap, luv_host host);
LUV_API void luv_runtime_clear_vars(luv_runtime* rt);
LUV_API luv_result luv_runtime_get(luv_runtime* rt, luv_str name, luv_value* out);
LUV_API luv_result luv_runtime_set(luv_runtime* rt, luv_str name, luv_value value);
LUV_API luv_result luv_runtime_persist(luv_runtime* rt, luv_str name, luv_value value);
LUV_API luv_result luv_runtime_command(luv_runtime* rt, luv_str name, int argc, const luv_value* argv, luv_value* out);
LUV_API luv_result luv_runtime_input(luv_runtime* rt, luv_str name, luv_str type, luv_value* out);
LUV_API void luv_runtime_log(luv_runtime* rt, int level, luv_str msg);

LUV_END_DECLS

#endif
