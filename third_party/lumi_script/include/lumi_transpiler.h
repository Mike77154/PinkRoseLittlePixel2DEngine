#ifndef LUMI_TRANSPILER_H
#define LUMI_TRANSPILER_H

#include "lumi_program.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum lumi_transpile_target {
    LUMI_TARGET_CANON = 0,
    LUMI_TARGET_LUA,
    LUMI_TARGET_PY,
    LUMI_TARGET_JS,
    LUMI_TARGET_IR,
    LUMI_TARGET_BYTECODE
} lumi_transpile_target;

int lumi_transpile_ast(const lumi_ast* ast, lumi_u8 target, lumi_emit_fn emit, void* user);
int lumi_transpile_program(const lumi_program* program, lumi_u8 target, lumi_emit_fn emit, void* user);
lumi_u8 lumi_transpile_target_from_cstr(const char* name);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_TRANSPILER_H */
