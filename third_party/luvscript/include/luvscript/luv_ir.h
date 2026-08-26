#ifndef LUV_IR_H
#define LUV_IR_H

#include "luv_bytecode.h"
#include "luv_arena.h"

LUV_BEGIN_DECLS

typedef enum luv_ir_op {
  LUV_IR_NOP = 0,
  LUV_IR_INSTR
} luv_ir_op;

typedef struct luv_ir_instr {
  luv_ir_op op;
  luv_bc_instr bc;
} luv_ir_instr;

typedef struct luv_ir {
  luv_ir_instr* code;
  int count;
  int cap;
} luv_ir;

LUV_API luv_result luv_ir_init(luv_ir* ir, luv_arena* arena, int cap);
LUV_API luv_result luv_ir_emit_bc(luv_ir* ir, luv_bc_instr bc, int* out_index);
LUV_API luv_result luv_ir_patch_jump(luv_ir* ir, int at, int target);
LUV_API luv_result luv_ir_to_bytecode(luv_ir* ir, luv_bytecode* bc);

LUV_END_DECLS

#endif
