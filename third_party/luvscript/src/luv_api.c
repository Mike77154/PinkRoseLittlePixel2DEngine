#include "luvscript/luv_api.h"

LUV_API luv_host luv_api_make_host(void* user,
                                   luv_result (*on_command)(void*, luv_str, int, const luv_value*, luv_value*),
                                   luv_result (*on_input)(void*, luv_str, luv_str, luv_value*),
                                   void (*log)(void*, int, luv_str)) {
  luv_host h;
  h.user = user;
  h.log = log;
  h.on_command = on_command;
  h.on_input = on_input;
  h.persist_get = LUV_NULL;
  h.persist_set = LUV_NULL;
  return h;
}
