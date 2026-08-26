#include "luvscript/luv_io.h"
#include "luvscript/luv_util.h"

LUV_API luv_result luv_io_write_bytes(luv_writer w, const char* bytes, luv_size len) {
  if (w.write == LUV_NULL) return LUV_ERR_UNSUPPORTED;
  if (bytes == LUV_NULL && len > 0) return LUV_ERR_RUNTIME;
  return w.write(w.user, bytes == LUV_NULL ? "" : bytes, len);
}

LUV_API luv_result luv_io_write_cstr(luv_writer w, const char* s) {
  return luv_io_write_bytes(w, s == LUV_NULL ? "" : s, luv_strlen(s));
}

LUV_API luv_result luv_io_write_str(luv_writer w, luv_str s) {
  return luv_io_write_bytes(w, s.ptr == LUV_NULL ? "" : s.ptr, s.len);
}

LUV_API luv_result luv_io_write_char(luv_writer w, char ch) {
  return luv_io_write_bytes(w, &ch, (luv_size)1);
}

LUV_API luv_result luv_io_write_int(luv_writer w, luv_int value) {
  char buf[32];
  luv_size n;
  n = luv_util_int_to_cstr(value, buf, (luv_size)sizeof(buf));
  return luv_io_write_bytes(w, buf, n);
}

LUV_API luv_result luv_io_write_fixed(luv_writer w, luv_fixed value, int decimals) {
  char buf[64];
  luv_size n;
  n = luv_util_fixed_to_cstr(value, decimals, buf, (luv_size)sizeof(buf));
  return luv_io_write_bytes(w, buf, n);
}

LUV_API luv_result luv_io_write_value(luv_writer w, luv_value value) {
  switch (value.kind) {
    case LUV_VAL_INT:
      return luv_io_write_int(w, value.as.i);
    case LUV_VAL_FIXED:
      return luv_io_write_fixed(w, value.as.fx, 3);
    case LUV_VAL_BOOL:
      return luv_io_write_cstr(w, value.as.b ? "true" : "false");
    case LUV_VAL_STR:
      return luv_io_write_str(w, value.as.s);
    default:
      break;
  }
  return luv_io_write_cstr(w, "none");
}
