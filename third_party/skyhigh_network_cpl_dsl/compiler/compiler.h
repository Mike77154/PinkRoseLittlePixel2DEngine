#ifndef CPL_COMPILER_H
#define CPL_COMPILER_H

#include "ast.h"
#include "ir.h"

int compiler_build_ir(const Program *program, IrProgram *ir, char *error, size_t error_cap);

#endif
