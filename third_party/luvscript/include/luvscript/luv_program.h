#ifndef LUV_PROGRAM_H
#define LUV_PROGRAM_H

#include "luv_ast.h"
#include "luv_bytecode.h"

LUV_BEGIN_DECLS

typedef struct luv_function_bc {
  luv_str name;
  luv_str* params;
  int paramc;
  luv_bytecode body;
} luv_function_bc;

typedef struct luv_event_bc {
  luv_str name;
  luv_bytecode body;
} luv_event_bc;

typedef struct luv_program {
  luv_stmt* top;
  luv_bytecode main_bc;
  luv_function_bc* functions;
  int function_count;
  int function_cap;
  luv_event_bc* events;
  int event_count;
  int event_cap;
  luv_bool compiled;
} luv_program;

LUV_API void luv_program_init(luv_program* prog);
LUV_API luv_function_bc* luv_program_find_function(luv_program* prog, luv_str name);
LUV_API luv_event_bc* luv_program_find_event(luv_program* prog, luv_str name);

LUV_END_DECLS

#endif
