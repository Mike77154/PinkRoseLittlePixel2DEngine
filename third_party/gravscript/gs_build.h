#ifndef GS_BUILD_H
#define GS_BUILD_H

#include "gs_ast.h"
#include "gs_bind.h"
#include "gs_runtime.h"
#include "gs_symtab.h"

int gs_build_module(const GsAst *ast, GsSymtab *st, GsBinder *binder, GsModule *mod, GsIrInstr *ir, gs_u16 *ir_count, GsDiag *diag);
int gs_emit_bc(const GsIrInstr *ir, gs_u16 ir_count, GsModule *mod, GsDiag *diag);

#endif
