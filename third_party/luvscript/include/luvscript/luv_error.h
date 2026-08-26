#ifndef LUV_ERROR_H
#define LUV_ERROR_H

#include "luv_common.h"

LUV_BEGIN_DECLS

LUV_API void luv_error_clear(luv_diag* diag);
LUV_API void luv_error_set(luv_diag* diag, luv_result code, luv_span span, luv_str detail);
LUV_API luv_bool luv_error_is_ok(const luv_diag* diag);
LUV_API const char* luv_error_name(luv_result code);
LUV_API luv_diag luv_error_make(luv_result code, luv_span span, luv_str detail);

LUV_END_DECLS

#endif
