#ifndef LUV_STREAM_H
#define LUV_STREAM_H

#include "luv_span.h"

LUV_BEGIN_DECLS

typedef struct luv_stream {
  const char* src;
  luv_size len;
  luv_size pos;
  luv_span span;
} luv_stream;

LUV_API void luv_stream_init(luv_stream* st, const char* src, luv_size len);
LUV_API luv_bool luv_stream_eof(const luv_stream* st);
LUV_API luv_u8 luv_stream_peek(const luv_stream* st);
LUV_API luv_u8 luv_stream_peek_next(const luv_stream* st);
LUV_API luv_u8 luv_stream_take(luv_stream* st);
LUV_API luv_bool luv_stream_match(luv_stream* st, luv_u8 byte);
LUV_API luv_span luv_stream_span(const luv_stream* st);

LUV_END_DECLS

#endif
