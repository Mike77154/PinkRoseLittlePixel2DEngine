#include "luvscript/luv_ir.h"

LUV_API luv_result luv_ir_init(luv_ir* ir, luv_arena* arena, int cap) {
  if (ir == LUV_NULL || arena == LUV_NULL) return LUV_ERR_RUNTIME;
  if (cap <= 0) cap = LUV_DEFAULT_BYTECODE_CAP;
  ir->code = (luv_ir_instr*)luv_arena_alloc_zero(arena, (luv_size)sizeof(luv_ir_instr) * (luv_size)cap, (luv_size)sizeof(void*));
  if (ir->code == LUV_NULL) return LUV_ERR_OOM;
  ir->count = 0;
  ir->cap = cap;
  return LUV_OK;
}

LUV_API luv_result luv_ir_emit_bc(luv_ir* ir, luv_bc_instr bc, int* out_index) {
  if (out_index != LUV_NULL) *out_index = -1;
  if (ir == LUV_NULL || ir->code == LUV_NULL) return LUV_ERR_RUNTIME;
  if (ir->count >= ir->cap) return LUV_ERR_LIMIT;
  ir->code[ir->count].op = LUV_IR_INSTR;
  ir->code[ir->count].bc = bc;
  if (out_index != LUV_NULL) *out_index = ir->count;
  ir->count++;
  return LUV_OK;
}

LUV_API luv_result luv_ir_patch_jump(luv_ir* ir, int at, int target) {
  if (ir == LUV_NULL || ir->code == LUV_NULL) return LUV_ERR_RUNTIME;
  if (at < 0 || at >= ir->count) return LUV_ERR_RUNTIME;
  ir->code[at].bc.a = target;
  return LUV_OK;
}

LUV_API luv_result luv_ir_to_bytecode(luv_ir* ir, luv_bytecode* bc) {
  int i;
  luv_result r;
  if (ir == LUV_NULL || bc == LUV_NULL) return LUV_ERR_RUNTIME;
  for (i = 0; i < ir->count; i++) {
    if (ir->code[i].op == LUV_IR_INSTR) {
      r = luv_bytecode_emit(bc, ir->code[i].bc, LUV_NULL);
      if (r != LUV_OK) return r;
    }
  }
  return LUV_OK;
}
