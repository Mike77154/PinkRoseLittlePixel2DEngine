#ifndef LUV_API_H
#define LUV_API_H

#include "luv_value.h"

LUV_BEGIN_DECLS

typedef struct luv_host {
  void* user;
  void (*log)(void* user, int level, luv_str msg);
  luv_result (*on_command)(void* user, luv_str verb, int argc, const luv_value* argv, luv_value* out);
  luv_result (*on_input)(void* user, luv_str name, luv_str type, luv_value* out);
  luv_result (*persist_get)(void* user, luv_str key, luv_value* out);
  luv_result (*persist_set)(void* user, luv_str key, luv_value val);
} luv_host;

typedef struct luv_writer {
  void* user;
  luv_result (*write)(void* user, const char* bytes, luv_size len);
} luv_writer;

LUV_API luv_host luv_api_make_host(void* user,
                                   luv_result (*on_command)(void*, luv_str, int, const luv_value*, luv_value*),
                                   luv_result (*on_input)(void*, luv_str, luv_str, luv_value*),
                                   void (*log)(void*, int, luv_str));

LUV_END_DECLS

#endif
