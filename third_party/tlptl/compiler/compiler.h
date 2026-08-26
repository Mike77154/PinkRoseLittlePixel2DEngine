#ifndef GK_COMPILER_H
#define GK_COMPILER_H

#include "bytecode.h"

int gk_compiler_compile_source(const char *source, GK_Arena *arena, GK_BytecodeProgram *program, GK_Error *error);

#endif
