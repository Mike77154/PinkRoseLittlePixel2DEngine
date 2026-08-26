#ifndef ATLN_IR_H
#define ATLN_IR_H

#include "atln_semantics.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ATLN_IrOp {
    ATLN_IR_LABEL = 0,
    ATLN_IR_NOP,
    ATLN_IR_PUSH_FRAME,
    ATLN_IR_POP_FRAME,
    ATLN_IR_RESET_FRAME,
    ATLN_IR_SET_PROP,
    ATLN_IR_PAUSE,
    ATLN_IR_INTERP_BEGIN,
    ATLN_IR_CALL_FUNCTION,
    ATLN_IR_SET_CHILD,
    ATLN_IR_TRANSFORM_EXPR,
    ATLN_IR_CONTAINS_BLOCK,
    ATLN_IR_TIME_GATE,
    ATLN_IR_EMIT_EVENT,
    ATLN_IR_WAIT_EVENT,
    ATLN_IR_SET_TIMEBASE_AT,
    ATLN_IR_JUMP,
    ATLN_IR_REPEAT,
    ATLN_IR_JOIN_INIT,
    ATLN_IR_FORK,
    ATLN_IR_ARRIVE,
    ATLN_IR_WAIT_JOIN,
    ATLN_IR_CHOICE,
    ATLN_IR_END_THREAD,
    ATLN_IR_END
} ATLN_IrOp;

typedef struct ATLN_IrInstr {
    ATLN_IrOp op;
    int a;
    int b;
    int c;
    int d;
    int line;
} ATLN_IrInstr;

typedef struct ATLN_IrProgram {
    ATLN_IrInstr *code;
    int count;
    int capacity;
} ATLN_IrProgram;

ATLN_Result atln_ir_init(ATLN_IrProgram *ir, ATLN_Arena *arena, int capacity);
ATLN_Result atln_ir_emit(ATLN_IrProgram *ir, ATLN_IrOp op, int a, int b, int c, int d, int line);
const char *atln_ir_op_name(ATLN_IrOp op);

#ifdef __cplusplus
}
#endif

#endif
