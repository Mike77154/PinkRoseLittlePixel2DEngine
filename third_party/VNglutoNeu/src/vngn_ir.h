#ifndef VNGN_IR_H
#define VNGN_IR_H

#include "vngn_ast.h"

typedef struct VngnInsn {
    VngnOpcode op;
    int arg0_sym;
    int arg1_sym;
    long imm0;
    int line;
} VngnInsn;

typedef struct VngnLabelInfo {
    int name_sym;
    int ip;
} VngnLabelInfo;

typedef struct VngnProgram {
    VngnInsn code[VNGN_MAX_PROGRAM_INSNS];
    int count;
    VngnLabelInfo labels[VNGN_MAX_LABELS];
    int label_count;
} VngnProgram;

void vngn_program_init(VngnProgram *program);
int vngn_program_emit(VngnProgram *program, VngnOpcode op, int arg0_sym, int arg1_sym, long imm0, int line);
int vngn_program_add_label(VngnProgram *program, int label_sym, int ip);
int vngn_program_find_label(const VngnProgram *program, int label_sym);
void vngn_dump_program(FILE *out, const VngnProgram *program, const VngnSymtab *symtab);

#endif
