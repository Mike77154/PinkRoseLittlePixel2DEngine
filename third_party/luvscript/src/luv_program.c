#include "luvscript/luv_program.h"

LUV_API void luv_program_init(luv_program* prog) {
  if (prog == LUV_NULL) return;
  luv_memzero(prog, (luv_size)sizeof(luv_program));
}

LUV_API luv_function_bc* luv_program_find_function(luv_program* prog, luv_str name) {
  int i;
  if (prog == LUV_NULL || prog->functions == LUV_NULL) return LUV_NULL;
  for (i = 0; i < prog->function_count; i++) {
    if (luv_str_eq(prog->functions[i].name, name)) return &prog->functions[i];
  }
  return LUV_NULL;
}

LUV_API luv_event_bc* luv_program_find_event(luv_program* prog, luv_str name) {
  int i;
  if (prog == LUV_NULL || prog->events == LUV_NULL) return LUV_NULL;
  for (i = 0; i < prog->event_count; i++) {
    if (luv_str_eq(prog->events[i].name, name)) return &prog->events[i];
  }
  return LUV_NULL;
}
