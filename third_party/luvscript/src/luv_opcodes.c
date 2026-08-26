#include "luvscript/luv_opcodes.h"

LUV_API const char* luv_opcode_name(luv_bc_op op) {
  switch (op) {
    case LUV_BC_NOP: return "NOP";
    case LUV_BC_PUSH: return "PUSH";
    case LUV_BC_LOAD: return "LOAD";
    case LUV_BC_STORE: return "STORE";
    case LUV_BC_STORE_PERSIST: return "STORE_PERSIST";
    case LUV_BC_ADD: return "ADD";
    case LUV_BC_SUB: return "SUB";
    case LUV_BC_MUL: return "MUL";
    case LUV_BC_DIV: return "DIV";
    case LUV_BC_EQ: return "EQ";
    case LUV_BC_NEQ: return "NEQ";
    case LUV_BC_LT: return "LT";
    case LUV_BC_LTE: return "LTE";
    case LUV_BC_GT: return "GT";
    case LUV_BC_GTE: return "GTE";
    case LUV_BC_AND: return "AND";
    case LUV_BC_OR: return "OR";
    case LUV_BC_NEG: return "NEG";
    case LUV_BC_NOT: return "NOT";
    case LUV_BC_JUMP: return "JUMP";
    case LUV_BC_JUMP_FALSE: return "JUMP_FALSE";
    case LUV_BC_POP: return "POP";
    case LUV_BC_CALL: return "CALL";
    case LUV_BC_INPUT: return "INPUT";
    case LUV_BC_RETURN: return "RETURN";
    case LUV_BC_HALT: return "HALT";
    default: break;
  }
  return "?";
}

LUV_API int luv_opcode_stack_in(luv_bc_instr ins) {
  switch (ins.op) {
    case LUV_BC_STORE:
    case LUV_BC_STORE_PERSIST:
    case LUV_BC_JUMP_FALSE:
    case LUV_BC_POP:
    case LUV_BC_RETURN:
      return 1;
    case LUV_BC_ADD:
    case LUV_BC_SUB:
    case LUV_BC_MUL:
    case LUV_BC_DIV:
    case LUV_BC_EQ:
    case LUV_BC_NEQ:
    case LUV_BC_LT:
    case LUV_BC_LTE:
    case LUV_BC_GT:
    case LUV_BC_GTE:
    case LUV_BC_AND:
    case LUV_BC_OR:
      return 2;
    case LUV_BC_NEG:
    case LUV_BC_NOT:
      return 1;
    case LUV_BC_CALL:
      return ins.a;
    default:
      break;
  }
  return 0;
}

LUV_API int luv_opcode_stack_out(luv_bc_instr ins) {
  switch (ins.op) {
    case LUV_BC_PUSH:
    case LUV_BC_LOAD:
    case LUV_BC_ADD:
    case LUV_BC_SUB:
    case LUV_BC_MUL:
    case LUV_BC_DIV:
    case LUV_BC_EQ:
    case LUV_BC_NEQ:
    case LUV_BC_LT:
    case LUV_BC_LTE:
    case LUV_BC_GT:
    case LUV_BC_GTE:
    case LUV_BC_AND:
    case LUV_BC_OR:
    case LUV_BC_NEG:
    case LUV_BC_NOT:
    case LUV_BC_CALL:
    case LUV_BC_INPUT:
      return 1;
    default:
      break;
  }
  return 0;
}

LUV_API luv_bool luv_opcode_is_branch(luv_bc_op op) {
  return (luv_bool)(op == LUV_BC_JUMP || op == LUV_BC_JUMP_FALSE || op == LUV_BC_RETURN || op == LUV_BC_HALT);
}

LUV_API luv_bool luv_opcode_has_name(luv_bc_op op) {
  return (luv_bool)(op == LUV_BC_LOAD || op == LUV_BC_STORE || op == LUV_BC_STORE_PERSIST || op == LUV_BC_CALL || op == LUV_BC_INPUT);
}

LUV_API luv_bool luv_opcode_has_value(luv_bc_op op) {
  return (luv_bool)(op == LUV_BC_PUSH);
}
