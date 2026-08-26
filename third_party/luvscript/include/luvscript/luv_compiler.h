#ifndef LUV_COMPILER_H
#define LUV_COMPILER_H

#include "luv_program.h"
#include "luv_ir.h"
#include "luv_symtab.h"
#include "luv_polysym.h"

LUV_BEGIN_DECLS

typedef struct luv_compile_config {
  int bytecode_capacity;
  int function_capacity;
  int event_capacity;
  int symbol_capacity;
} luv_compile_config;

typedef struct luv_compiler {
  luv_arena* arena;
  luv_diag diag;
  luv_compile_config cfg;
  luv_symtab symbols;
  luv_polysym overloads;
  int temp_id;
} luv_compiler;

LUV_API void luv_compiler_init(luv_compiler* c, luv_arena* arena, luv_compile_config cfg);
LUV_API luv_result luv_compile_program(luv_compiler* c, luv_program* prog);

LUV_END_DECLS

#endif
