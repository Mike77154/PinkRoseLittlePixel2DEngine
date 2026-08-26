#include "bytecode.h"

#include <stdio.h>

static int bytecode_emit(Bytecode *bc, int op, int a, int b, int c, char *error, size_t error_cap)
{
    if (bc->count + 4 > CPL_MAX_BC_WORDS) {
        sprintf(error, "bytecode capacity exceeded");
        (void)error_cap;
        return 0;
    }
    bc->words[bc->count++] = op;
    bc->words[bc->count++] = a;
    bc->words[bc->count++] = b;
    bc->words[bc->count++] = c;
    return 1;
}

const char *opcode_name(Opcode op)
{
    switch (op) {
    case OP_NOP: return "OP_NOP";
    case OP_BEGIN_PROFILE: return "OP_BEGIN_PROFILE";
    case OP_SET_TARGET: return "OP_SET_TARGET";
    case OP_BEGIN_MODULE: return "OP_BEGIN_MODULE";
    case OP_SET_FIELD: return "OP_SET_FIELD";
    case OP_END_MODULE: return "OP_END_MODULE";
    case OP_BEGIN_STATE: return "OP_BEGIN_STATE";
    case OP_BEGIN_PATCH: return "OP_BEGIN_PATCH";
    case OP_END_PATCH: return "OP_END_PATCH";
    case OP_END_STATE: return "OP_END_STATE";
    case OP_RULE: return "OP_RULE";
    case OP_END_PROFILE: return "OP_END_PROFILE";
    case OP_HALT: return "OP_HALT";
    }
    return "OP_UNKNOWN";
}

int bytecode_from_ir(const IrProgram *ir, Bytecode *bc, char *error, size_t error_cap)
{
    int i;
    bc->count = 0;

    for (i = 0; i < ir->count; ++i) {
        const IrInstr *ins;
        int op;

        ins = &ir->items[i];
        switch (ins->op) {
        case IR_BEGIN_PROFILE: op = OP_BEGIN_PROFILE; break;
        case IR_SET_TARGET: op = OP_SET_TARGET; break;
        case IR_BEGIN_MODULE: op = OP_BEGIN_MODULE; break;
        case IR_SET_FIELD: op = OP_SET_FIELD; break;
        case IR_END_MODULE: op = OP_END_MODULE; break;
        case IR_BEGIN_STATE: op = OP_BEGIN_STATE; break;
        case IR_BEGIN_PATCH: op = OP_BEGIN_PATCH; break;
        case IR_END_PATCH: op = OP_END_PATCH; break;
        case IR_END_STATE: op = OP_END_STATE; break;
        case IR_RULE: op = OP_RULE; break;
        case IR_END_PROFILE: op = OP_END_PROFILE; break;
        default:
            sprintf(error, "cannot lower IR opcode %d", (int)ins->op);
            return 0;
        }

        if (!bytecode_emit(bc, op, ins->a, ins->b, ins->c, error, error_cap)) {
            return 0;
        }
    }

    if (!bytecode_emit(bc, OP_HALT, 0, 0, 0, error, error_cap)) {
        return 0;
    }

    return 1;
}

void bytecode_dump(const Bytecode *bc, const Symtab *symtab, FILE *out)
{
    int ip;
    for (ip = 0; ip + 3 < bc->count; ip += 4) {
        int op;
        int a;
        int b;
        int c;
        op = bc->words[ip];
        a = bc->words[ip + 1];
        b = bc->words[ip + 2];
        c = bc->words[ip + 3];

        fprintf(out, "%04d %-18s a=%d(%s) b=%d(%s) c=%d\n",
            ip / 4,
            opcode_name((Opcode)op),
            a, symtab_get(symtab, a),
            b, symtab_get(symtab, b),
            c);
    }
}
