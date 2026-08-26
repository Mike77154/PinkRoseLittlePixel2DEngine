#include "luvscript/luv_build.h"

LUV_API luv_build_info luv_get_build_info(void) {
  luv_build_info b;
  b.name = luv_str_lit("LuvScript");
  b.version = luv_str_lit("0.2.0-c89-modular");
  b.profile = luv_str_lit("arena-fixed-bytecode");
  b.c89_core = LUV_TRUE;
  b.arena_only = LUV_TRUE;
  b.fixed_point = LUV_TRUE;
  return b;
}
