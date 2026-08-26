#include "vngn_ir.h"

void vngn_program_init(VngnProgram *program)
{
    program->count = 0;
    program->label_count = 0;
}

int vngn_program_emit(VngnProgram *program, VngnOpcode op, int arg0_sym, int arg1_sym, long imm0, int line)
{
    if (program->count >= VNGN_MAX_PROGRAM_INSNS) {
        return VNGN_ERR;
    }
    program->code[program->count].op = op;
    program->code[program->count].arg0_sym = arg0_sym;
    program->code[program->count].arg1_sym = arg1_sym;
    program->code[program->count].imm0 = imm0;
    program->code[program->count].line = line;
    program->count += 1;
    return program->count - 1;
}

int vngn_program_add_label(VngnProgram *program, int label_sym, int ip)
{
    int i;

    for (i = 0; i < program->label_count; ++i) {
        if (program->labels[i].name_sym == label_sym) {
            program->labels[i].ip = ip;
            return i;
        }
    }

    if (program->label_count >= VNGN_MAX_LABELS) {
        return VNGN_ERR;
    }

    program->labels[program->label_count].name_sym = label_sym;
    program->labels[program->label_count].ip = ip;
    program->label_count += 1;
    return program->label_count - 1;
}

int vngn_program_find_label(const VngnProgram *program, int label_sym)
{
    int i;
    for (i = 0; i < program->label_count; ++i) {
        if (program->labels[i].name_sym == label_sym) {
            return program->labels[i].ip;
        }
    }
    return -1;
}

void vngn_dump_program(FILE *out, const VngnProgram *program, const VngnSymtab *symtab)
{
    int i;
    const char *a0;
    const char *a1;

    for (i = 0; i < program->count; ++i) {
        a0 = vngn_symtab_text(symtab, program->code[i].arg0_sym);
        a1 = vngn_symtab_text(symtab, program->code[i].arg1_sym);
        if (a0 == NULL) {
            a0 = "";
        }
        if (a1 == NULL) {
            a1 = "";
        }
        fprintf(out, "%4d  %-16s  a0=%-24s  a1=%-24s  imm=%ld  line=%d\n",
                i,
                vngn_opcode_name(program->code[i].op),
                a0, a1,
                program->code[i].imm0,
                program->code[i].line);
    }
}
