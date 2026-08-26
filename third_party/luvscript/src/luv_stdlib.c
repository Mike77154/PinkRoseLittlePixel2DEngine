#include "luvscript/luv_stdlib.h"
#include "luvscript/luv_builtins.h"

LUV_API luv_result luv_stdlib_install(luv_runtime* rt) {
  return luv_builtins_install(rt);
}
