#ifndef VNGN_TRANSPILER_H
#define VNGN_TRANSPILER_H

#include "vngn_ir.h"

int vngn_transpile(const VngnAst *ast,
                   VngnSymtab *symtab,
                   VngnArena *arena,
                   VngnBindings *bindings,
                   VngnProgram *program);

#endif
