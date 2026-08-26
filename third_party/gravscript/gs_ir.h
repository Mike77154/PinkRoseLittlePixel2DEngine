#ifndef GS_IR_H
#define GS_IR_H

#include "gs_types.h"

typedef enum GsIrOp
{
    GS_IR_NOP = 0,
    GS_IR_TEST_ENTER_TAG,
    GS_IR_TEST_EXIT_TAG,
    GS_IR_TEST_EQ_BOOL,
    GS_IR_TEST_EQ_SYM,
    GS_IR_TEST_EQ_F32,
    GS_IR_TEST_LT_F32,
    GS_IR_TEST_LE_F32,
    GS_IR_TEST_GT_F32,
    GS_IR_TEST_GE_F32,
    GS_IR_JZ,
    GS_IR_JNZ,
    GS_IR_JMP,
    GS_IR_SET_F32,
    GS_IR_ADD_F32,
    GS_IR_SUB_F32,
    GS_IR_MUL_F32,
    GS_IR_DIV_F32,
    GS_IR_NOISE_F32,
    GS_IR_SET_BOOL,
    GS_IR_SET_SYM,
    GS_IR_CALL,
    GS_IR_HALT
} GsIrOp;

typedef struct GsIrInstr
{
    gs_u8  op;
    gs_u8  scope;
    gs_u16 a;
    gs_u16 b;
    gs_u16 c;
    gs_f32 imm;
} GsIrInstr;

#endif
