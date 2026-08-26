#ifndef CPL_BYTECODE_H
#define CPL_BYTECODE_H

#include <stdio.h>

#include "ir.h"
#include "symtab.h"

#define CPL_MAX_BC_WORDS 16384

#include "opcodes.h"

typedef struct Bytecode {
    int words[CPL_MAX_BC_WORDS];
    int count;
} Bytecode;

int bytecode_from_ir(const IrProgram *ir, Bytecode *bc, char *error, size_t error_cap);
const char *opcode_name(Opcode op);
void bytecode_dump(const Bytecode *bc, const Symtab *symtab, FILE *out);

#endif
