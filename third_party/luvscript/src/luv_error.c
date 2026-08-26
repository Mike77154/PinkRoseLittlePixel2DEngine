#include "luvscript/luv_error.h"

LUV_API void luv_error_clear(luv_diag* diag) {
  if (diag == LUV_NULL) return;
  diag->code = LUV_OK;
  diag->span.offset = (luv_u32)0;
  diag->span.line = (luv_u32)1;
  diag->span.col = (luv_u32)1;
  diag->detail = luv_str_lit("");
}

LUV_API void luv_error_set(luv_diag* diag, luv_result code, luv_span span, luv_str detail) {
  if (diag == LUV_NULL) return;
  if (diag->code != LUV_OK) return;
  diag->code = code;
  diag->span = span;
  diag->detail = detail;
}

LUV_API luv_bool luv_error_is_ok(const luv_diag* diag) {
  if (diag == LUV_NULL) return LUV_TRUE;
  return (luv_bool)(diag->code == LUV_OK);
}

LUV_API const char* luv_error_name(luv_result code) {
  switch (code) {
    case LUV_OK: return "OK";
    case LUV_ERR_OOM: return "ERR_OOM";
    case LUV_ERR_LEX: return "ERR_LEX";
    case LUV_ERR_PARSE: return "ERR_PARSE";
    case LUV_ERR_RUNTIME: return "ERR_RUNTIME";
    case LUV_ERR_NOT_FOUND: return "ERR_NOT_FOUND";
    case LUV_ERR_BAD_TYPE: return "ERR_BAD_TYPE";
    case LUV_ERR_OVERFLOW: return "ERR_OVERFLOW";
    case LUV_ERR_UNSUPPORTED: return "ERR_UNSUPPORTED";
    case LUV_ERR_LIMIT: return "ERR_LIMIT";
    default: break;
  }
  return "ERR_UNKNOWN";
}

LUV_API luv_diag luv_error_make(luv_result code, luv_span span, luv_str detail) {
  luv_diag diag;
  diag.code = code;
  diag.span = span;
  diag.detail = detail;
  return diag;
}
