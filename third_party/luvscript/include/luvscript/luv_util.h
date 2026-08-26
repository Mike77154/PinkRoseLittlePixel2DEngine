#ifndef LUV_UTIL_H
#define LUV_UTIL_H

#include "luv_value.h"

LUV_BEGIN_DECLS

LUV_API luv_bool luv_util_str_has_prefix(luv_str s, luv_str prefix);
LUV_API luv_bool luv_util_str_has_suffix(luv_str s, luv_str suffix);
LUV_API luv_result luv_util_parse_int(luv_str s, luv_int* out);
LUV_API luv_result luv_util_parse_fixed(luv_str s, luv_fixed* out);
LUV_API luv_size luv_util_int_to_cstr(luv_int value, char* out, luv_size cap);
LUV_API luv_size luv_util_fixed_to_cstr(luv_fixed value, int decimals, char* out, luv_size cap);
LUV_API luv_type_id luv_util_value_type(luv_value value);
LUV_API luv_str luv_util_value_type_name(luv_value value);

LUV_END_DECLS

#endif
