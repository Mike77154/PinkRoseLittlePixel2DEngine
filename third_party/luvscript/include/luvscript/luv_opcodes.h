#ifndef LUV_OPCODES_H
#define LUV_OPCODES_H

#include "luv_bytecode.h"

LUV_BEGIN_DECLS

LUV_API const char* luv_opcode_name(luv_bc_op op);
LUV_API int luv_opcode_stack_in(luv_bc_instr ins);
LUV_API int luv_opcode_stack_out(luv_bc_instr ins);
LUV_API luv_bool luv_opcode_is_branch(luv_bc_op op);
LUV_API luv_bool luv_opcode_has_name(luv_bc_op op);
LUV_API luv_bool luv_opcode_has_value(luv_bc_op op);

LUV_END_DECLS

#endif
