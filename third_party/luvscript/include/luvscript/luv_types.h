#ifndef LUV_TYPES_H
#define LUV_TYPES_H

#include "luv_common.h"

LUV_BEGIN_DECLS

typedef enum luv_type_id {
  LUV_TYPE_NONE = 0,
  LUV_TYPE_INT,
  LUV_TYPE_FIXED,
  LUV_TYPE_BOOL,
  LUV_TYPE_STR,
  LUV_TYPE_COMMAND,
  LUV_TYPE_USER = 1000
} luv_type_id;

typedef struct luv_type_desc {
  luv_type_id id;
  luv_str name;
  luv_u32 flags;
} luv_type_desc;

LUV_API luv_fixed luv_fixed_from_int(luv_int v);
LUV_API luv_int luv_fixed_to_int(luv_fixed v);
LUV_API luv_fixed luv_fixed_from_parts(luv_int whole, luv_int frac, luv_int frac_scale, luv_bool neg);
LUV_API luv_fixed luv_fixed_add(luv_fixed a, luv_fixed b);
LUV_API luv_fixed luv_fixed_sub(luv_fixed a, luv_fixed b);
LUV_API luv_fixed luv_fixed_mul(luv_fixed a, luv_fixed b);
LUV_API luv_fixed luv_fixed_div(luv_fixed a, luv_fixed b, luv_result* out_status);
LUV_API luv_type_desc luv_type_desc_make(luv_type_id id, luv_str name, luv_u32 flags);

LUV_END_DECLS

#endif
