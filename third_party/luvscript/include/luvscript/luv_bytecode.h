#ifndef LUV_BYTECODE_H
#define LUV_BYTECODE_H

#include "luv_value.h"

LUV_BEGIN_DECLS

typedef enum luv_bc_op {
  LUV_BC_NOP = 0,
  LUV_BC_PUSH,
  LUV_BC_LOAD,
  LUV_BC_STORE,
  LUV_BC_STORE_PERSIST,
  LUV_BC_ADD,
  LUV_BC_SUB,
  LUV_BC_MUL,
  LUV_BC_DIV,
  LUV_BC_EQ,
  LUV_BC_NEQ,
  LUV_BC_LT,
  LUV_BC_LTE,
  LUV_BC_GT,
  LUV_BC_GTE,
  LUV_BC_AND,
  LUV_BC_OR,
  LUV_BC_NEG,
  LUV_BC_NOT,
  LUV_BC_JUMP,
  LUV_BC_JUMP_FALSE,
  LUV_BC_POP,
  LUV_BC_CALL,
  LUV_BC_INPUT,
  LUV_BC_RETURN,
  LUV_BC_HALT
} luv_bc_op;

typedef struct luv_bc_instr {
  luv_bc_op op;
  int a;
  int b;
  luv_str name;
  luv_str aux;
  luv_value value;
  luv_span span;
} luv_bc_instr;

typedef struct luv_bytecode {
  luv_bc_instr* code;
  int count;
  int cap;
} luv_bytecode;

struct luv_arena;

LUV_API luv_result luv_bytecode_init(luv_bytecode* bc, struct luv_arena* arena, int cap);
LUV_API luv_result luv_bytecode_emit(luv_bytecode* bc, luv_bc_instr ins, int* out_index);
LUV_API luv_result luv_bytecode_patch_jump(luv_bytecode* bc, int at, int target);
LUV_API luv_bc_instr luv_bc_make(luv_bc_op op, luv_span sp);
LUV_API const char* luv_bc_op_name(luv_bc_op op);

LUV_END_DECLS

#endif
