#include "luvscript/luv_types.h"

LUV_API luv_fixed luv_fixed_from_int(luv_int v) {
  return (luv_fixed)(v << LUV_FIXED_SHIFT);
}

LUV_API luv_int luv_fixed_to_int(luv_fixed v) {
  return (luv_int)(v >> LUV_FIXED_SHIFT);
}

LUV_API luv_fixed luv_fixed_from_parts(luv_int whole, luv_int frac, luv_int frac_scale, luv_bool neg) {
  luv_fixed w;
  luv_fixed f;
  if (frac_scale <= 0) frac_scale = 1;
  w = (luv_fixed)(whole << LUV_FIXED_SHIFT);
  f = (luv_fixed)((frac * LUV_FIXED_ONE) / frac_scale);
  if (neg) return (luv_fixed)(-(w + f));
  return (luv_fixed)(w + f);
}

LUV_API luv_fixed luv_fixed_add(luv_fixed a, luv_fixed b) {
  return (luv_fixed)(a + b);
}

LUV_API luv_fixed luv_fixed_sub(luv_fixed a, luv_fixed b) {
  return (luv_fixed)(a - b);
}

LUV_API luv_fixed luv_fixed_mul(luv_fixed a, luv_fixed b) {
  return (luv_fixed)((a * b) >> LUV_FIXED_SHIFT);
}

LUV_API luv_fixed luv_fixed_div(luv_fixed a, luv_fixed b, luv_result* out_status) {
  if (b == 0) {
    if (out_status != LUV_NULL) *out_status = LUV_ERR_BAD_TYPE;
    return 0;
  }
  if (out_status != LUV_NULL) *out_status = LUV_OK;
  return (luv_fixed)((a << LUV_FIXED_SHIFT) / b);
}

LUV_API luv_type_desc luv_type_desc_make(luv_type_id id, luv_str name, luv_u32 flags) {
  luv_type_desc d;
  d.id = id;
  d.name = name;
  d.flags = flags;
  return d;
}
