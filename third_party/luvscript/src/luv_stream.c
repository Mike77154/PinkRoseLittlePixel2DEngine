#include "luvscript/luv_stream.h"

LUV_API void luv_stream_init(luv_stream* st, const char* src, luv_size len) {
  if (st == LUV_NULL) return;
  st->src = src;
  if (src == LUV_NULL) len = 0;
  if (len == 0 && src != LUV_NULL) len = luv_strlen(src);
  st->len = len;
  st->pos = 0;
  st->span = luv_span_make((luv_u32)0, (luv_u32)1, (luv_u32)1);
}

LUV_API luv_bool luv_stream_eof(const luv_stream* st) {
  if (st == LUV_NULL || st->src == LUV_NULL) return LUV_TRUE;
  return (luv_bool)(st->pos >= st->len);
}

LUV_API luv_u8 luv_stream_peek(const luv_stream* st) {
  if (luv_stream_eof(st)) return (luv_u8)0;
  return (luv_u8)st->src[st->pos];
}

LUV_API luv_u8 luv_stream_peek_next(const luv_stream* st) {
  if (st == LUV_NULL || st->src == LUV_NULL) return (luv_u8)0;
  if (st->pos + 1 >= st->len) return (luv_u8)0;
  return (luv_u8)st->src[st->pos + 1];
}

LUV_API luv_u8 luv_stream_take(luv_stream* st) {
  luv_u8 c;
  if (luv_stream_eof(st)) return (luv_u8)0;
  c = (luv_u8)st->src[st->pos];
  st->pos++;
  st->span = luv_span_advance(st->span, c);
  return c;
}

LUV_API luv_bool luv_stream_match(luv_stream* st, luv_u8 byte) {
  if (luv_stream_peek(st) != byte) return LUV_FALSE;
  (void)luv_stream_take(st);
  return LUV_TRUE;
}

LUV_API luv_span luv_stream_span(const luv_stream* st) {
  if (st == LUV_NULL) return luv_span_make((luv_u32)0, (luv_u32)1, (luv_u32)1);
  return st->span;
}
