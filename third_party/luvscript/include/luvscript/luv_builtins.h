#ifndef LUV_BUILTINS_H
#define LUV_BUILTINS_H

#include "luv_runtime.h"

LUV_BEGIN_DECLS

typedef struct luv_builtin_desc {
  const char* name;
  luv_native_fn fn;
  int min_args;
  int max_args;
} luv_builtin_desc;

LUV_API luv_result luv_builtin_abs(void* user, int argc, const luv_value* argv, luv_value* out);
LUV_API luv_result luv_builtin_min(void* user, int argc, const luv_value* argv, luv_value* out);
LUV_API luv_result luv_builtin_max(void* user, int argc, const luv_value* argv, luv_value* out);
LUV_API luv_result luv_builtin_clamp(void* user, int argc, const luv_value* argv, luv_value* out);
LUV_API luv_result luv_builtin_len(void* user, int argc, const luv_value* argv, luv_value* out);
LUV_API luv_result luv_builtin_truthy(void* user, int argc, const luv_value* argv, luv_value* out);
LUV_API luv_result luv_builtin_type(void* user, int argc, const luv_value* argv, luv_value* out);
LUV_API luv_result luv_builtin_fixed(void* user, int argc, const luv_value* argv, luv_value* out);
LUV_API luv_result luv_builtin_int(void* user, int argc, const luv_value* argv, luv_value* out);
LUV_API luv_result luv_builtin_trace(void* user, int argc, const luv_value* argv, luv_value* out);
LUV_API luv_result luv_builtin_print(void* user, int argc, const luv_value* argv, luv_value* out);
LUV_API int luv_builtins_count(void);
LUV_API const luv_builtin_desc* luv_builtins_get(int index);
LUV_API luv_result luv_builtins_install(luv_runtime* rt);

LUV_END_DECLS

#endif
