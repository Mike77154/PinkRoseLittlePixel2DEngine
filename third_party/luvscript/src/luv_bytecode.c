#include "luvscript/luv_bytecode.h"
#include "luvscript/luv_arena.h"
#include "luvscript/luv_opcodes.h"

LUV_API luv_result luv_bytecode_init(luv_bytecode* bc, luv_arena* arena, int cap) {
  if (bc == LUV_NULL || arena == LUV_NULL) return LUV_ERR_RUNTIME;
  if (cap <= 0) cap = LUV_DEFAULT_BYTECODE_CAP;
  bc->code = (luv_bc_instr*)luv_arena_alloc_zero(arena, (luv_size)sizeof(luv_bc_instr) * (luv_size)cap, (luv_size)sizeof(void*));
  if (bc->code == LUV_NULL) return LUV_ERR_OOM;
  bc->count = 0;
  bc->cap = cap;
  return LUV_OK;
}

LUV_API luv_bc_instr luv_bc_make(luv_bc_op op, luv_span sp) {
  luv_bc_instr ins;
  luv_memzero(&ins, (luv_size)sizeof(ins));
  ins.op = op;
  ins.span = sp;
  ins.value = luv_val_none();
  return ins;
}

LUV_API luv_result luv_bytecode_emit(luv_bytecode* bc, luv_bc_instr ins, int* out_index) {
  if (out_index != LUV_NULL) *out_index = -1;
  if (bc == LUV_NULL || bc->code == LUV_NULL) return LUV_ERR_RUNTIME;
  if (bc->count >= bc->cap) return LUV_ERR_LIMIT;
  bc->code[bc->count] = ins;
  if (out_index != LUV_NULL) *out_index = bc->count;
  bc->count++;
  return LUV_OK;
}

LUV_API luv_result luv_bytecode_patch_jump(luv_bytecode* bc, int at, int target) {
  if (bc == LUV_NULL || bc->code == LUV_NULL) return LUV_ERR_RUNTIME;
  if (at < 0 || at >= bc->count) return LUV_ERR_RUNTIME;
  bc->code[at].a = target;
  return LUV_OK;
}

LUV_API const char* luv_bc_op_name(luv_bc_op op) {
  return luv_opcode_name(op);
}
