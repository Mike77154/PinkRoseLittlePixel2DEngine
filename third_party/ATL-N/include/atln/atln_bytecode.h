#ifndef ATLN_BYTECODE_H
#define ATLN_BYTECODE_H

#include "atln_ir.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ATLN_OpCode {
    ATLN_OP_NOP = 0,
    ATLN_OP_PUSH_FRAME,
    ATLN_OP_POP_FRAME,
    ATLN_OP_RESET_FRAME,
    ATLN_OP_SET_PROP,
    ATLN_OP_PAUSE,
    ATLN_OP_INTERP_BEGIN,
    ATLN_OP_CALL_FUNCTION,
    ATLN_OP_SET_CHILD,
    ATLN_OP_TRANSFORM_EXPR,
    ATLN_OP_CONTAINS_BLOCK,
    ATLN_OP_TIME_GATE,
    ATLN_OP_EMIT_EVENT,
    ATLN_OP_WAIT_EVENT,
    ATLN_OP_SET_TIMEBASE_AT,
    ATLN_OP_JUMP,
    ATLN_OP_REPEAT,
    ATLN_OP_JOIN_INIT,
    ATLN_OP_FORK,
    ATLN_OP_ARRIVE,
    ATLN_OP_WAIT_JOIN,
    ATLN_OP_CHOICE,
    ATLN_OP_END_THREAD,
    ATLN_OP_END
} ATLN_OpCode;

typedef struct ATLN_BcInstr {
    ATLN_OpCode op;
    int a;
    int b;
    int c;
    int d;
    int line;
} ATLN_BcInstr;

typedef struct ATLN_BytecodeBuffer {
    ATLN_BcInstr *code;
    int count;
    int capacity;
} ATLN_BytecodeBuffer;

const char *atln_opcode_name(ATLN_OpCode op);
ATLN_Result atln_bytecode_init(ATLN_BytecodeBuffer *bc, ATLN_Arena *arena, int capacity);
ATLN_Result atln_bytecode_from_ir(const ATLN_IrProgram *ir, ATLN_BytecodeBuffer *bc, ATLN_Diagnostic *diag);

#ifdef __cplusplus
}
#endif

#endif
