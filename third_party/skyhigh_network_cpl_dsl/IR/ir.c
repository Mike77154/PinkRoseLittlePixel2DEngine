#include "ir.h"

#include <stdio.h>

int ir_emit(IrProgram *ir, IrOp op, int a, int b, int c, char *error, size_t error_cap)
{
    if (ir->count >= CPL_MAX_IR) {
        sprintf(error, "IR capacity exceeded");
        (void)error_cap;
        return 0;
    }
    ir->items[ir->count].op = op;
    ir->items[ir->count].a = a;
    ir->items[ir->count].b = b;
    ir->items[ir->count].c = c;
    ++ir->count;
    return 1;
}

const char *ir_op_name(IrOp op)
{
    switch (op) {
    case IR_NOP: return "IR_NOP";
    case IR_BEGIN_PROFILE: return "IR_BEGIN_PROFILE";
    case IR_SET_TARGET: return "IR_SET_TARGET";
    case IR_BEGIN_MODULE: return "IR_BEGIN_MODULE";
    case IR_SET_FIELD: return "IR_SET_FIELD";
    case IR_END_MODULE: return "IR_END_MODULE";
    case IR_BEGIN_STATE: return "IR_BEGIN_STATE";
    case IR_BEGIN_PATCH: return "IR_BEGIN_PATCH";
    case IR_END_PATCH: return "IR_END_PATCH";
    case IR_END_STATE: return "IR_END_STATE";
    case IR_RULE: return "IR_RULE";
    case IR_END_PROFILE: return "IR_END_PROFILE";
    }
    return "IR_UNKNOWN";
}

void ir_dump(const IrProgram *ir, const Symtab *symtab, FILE *out)
{
    int i;
    for (i = 0; i < ir->count; ++i) {
        const IrInstr *ins;
        ins = &ir->items[i];
        fprintf(out, "%04d %-18s a=%d(%s) b=%d(%s) c=%d\n",
            i,
            ir_op_name(ins->op),
            ins->a, symtab_get(symtab, ins->a),
            ins->b, symtab_get(symtab, ins->b),
            ins->c);
    }
}
