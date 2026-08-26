#ifndef GS_TRANSPILE_H
#define GS_TRANSPILE_H

#include "gs_ast.h"
#include "gs_diag.h"
#include "gs_runtime.h"
#include "gs_symtab.h"

int gs_transpile_canonical(const GsAst *ast, GsSymtab *st, char *out, gs_u32 cap, gs_u32 *used, GsDiag *diag);
int gs_transpile_c_header(const GsModule *mod, GsSymtab *st, char *out, gs_u32 cap, gs_u32 *used, GsDiag *diag);

#endif
