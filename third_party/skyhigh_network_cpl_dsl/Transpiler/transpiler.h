#ifndef CPL_TRANSPILER_H
#define CPL_TRANSPILER_H

#include <stdio.h>

#include "ast.h"
#include "symtab.h"

int transpiler_emit_c89_comment(const Program *program, const Symtab *symtab, FILE *out);

#endif
