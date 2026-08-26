#ifndef LUV_SPAN_H
#define LUV_SPAN_H

#include "luv_common.h"

LUV_BEGIN_DECLS

LUV_API luv_span luv_span_make(luv_u32 offset, luv_u32 line, luv_u32 col);
LUV_API luv_span luv_span_zero(void);
LUV_API luv_bool luv_span_eq(luv_span a, luv_span b);
LUV_API luv_span luv_span_advance(luv_span sp, luv_u8 byte);
LUV_API luv_span luv_span_join(luv_span a, luv_span b);

LUV_END_DECLS

#endif
