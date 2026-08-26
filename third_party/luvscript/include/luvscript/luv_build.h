#ifndef LUV_BUILD_H
#define LUV_BUILD_H

#include "luv_common.h"

LUV_BEGIN_DECLS

typedef struct luv_build_info {
  luv_str name;
  luv_str version;
  luv_str profile;
  luv_bool c89_core;
  luv_bool arena_only;
  luv_bool fixed_point;
} luv_build_info;

LUV_API luv_build_info luv_get_build_info(void);

LUV_END_DECLS

#endif
