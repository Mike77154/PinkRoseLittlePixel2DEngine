#include "luvscript/luvscript.h"

LUV_API luv_result luv_warper_call_host(luv_host* host, luv_str verb, int argc, const luv_value* argv, luv_value* out) {
  if (!host || !host->on_command) return LUV_ERR_UNSUPPORTED;
  return host->on_command(host->user, verb, argc, argv, out);
}
