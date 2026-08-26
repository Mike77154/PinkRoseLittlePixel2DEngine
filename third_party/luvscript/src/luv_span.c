#include "luvscript/luv_span.h"

LUV_API luv_span luv_span_make(luv_u32 offset, luv_u32 line, luv_u32 col) {
  luv_span sp;
  sp.offset = offset;
  sp.line = line;
  sp.col = col;
  return sp;
}

LUV_API luv_span luv_span_zero(void) {
  return luv_span_make((luv_u32)0, (luv_u32)0, (luv_u32)0);
}

LUV_API luv_bool luv_span_eq(luv_span a, luv_span b) {
  return (luv_bool)(a.offset == b.offset && a.line == b.line && a.col == b.col);
}

LUV_API luv_span luv_span_advance(luv_span sp, luv_u8 byte) {
  sp.offset++;
  if (byte == (luv_u8)'\n') {
    sp.line++;
    sp.col = (luv_u32)1;
  } else {
    sp.col++;
  }
  return sp;
}

LUV_API luv_span luv_span_join(luv_span a, luv_span b) {
  if (a.offset <= b.offset) return a;
  return b;
}
