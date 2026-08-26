#ifndef ATLN_TRANSPILER_H
#define ATLN_TRANSPILER_H

#include "atln_program.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_TranspileOptions {
    ATLN_Bool keep_ir;
} ATLN_TranspileOptions;

void atln_transpile_options_default(ATLN_TranspileOptions *options);
ATLN_Result atln_transpile_ast_to_ir(const ATLN_AstProgram *ast, ATLN_Program *program, const ATLN_TranspileOptions *options, ATLN_Diagnostic *diag);

#ifdef __cplusplus
}
#endif

#endif
