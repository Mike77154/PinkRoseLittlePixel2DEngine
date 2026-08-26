#ifndef CPL_IR_H
#define CPL_IR_H

#include <stdio.h>

#include "symtab.h"

#define CPL_MAX_IR 4096

typedef enum IrOp {
    IR_NOP = 0,
    IR_BEGIN_PROFILE,
    IR_SET_TARGET,
    IR_BEGIN_MODULE,
    IR_SET_FIELD,
    IR_END_MODULE,
    IR_BEGIN_STATE,
    IR_BEGIN_PATCH,
    IR_END_PATCH,
    IR_END_STATE,
    IR_RULE,
    IR_END_PROFILE
} IrOp;

typedef struct IrInstr {
    IrOp op;
    int a;
    int b;
    int c;
} IrInstr;

typedef struct IrProgram {
    IrInstr items[CPL_MAX_IR];
    int count;
} IrProgram;

int ir_emit(IrProgram *ir, IrOp op, int a, int b, int c, char *error, size_t error_cap);
const char *ir_op_name(IrOp op);
void ir_dump(const IrProgram *ir, const Symtab *symtab, FILE *out);

#endif
