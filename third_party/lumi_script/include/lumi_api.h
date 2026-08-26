#ifndef LUMI_API_H
#define LUMI_API_H

#include "lumi_compiler.h"
#include "lumi_stdlib.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_api_workspace {
    lumi_token      tokens[LUMI_MAX_TOKENS];
    lumi_node       nodes[LUMI_MAX_NODES];
    lumi_list_node  lists[LUMI_MAX_LIST_NODES];
    lumi_symbol     symbols[LUMI_MAX_SYMBOLS];
    lumi_ir_instr   ir[LUMI_MAX_IR];
    lumi_bc_instr   code[LUMI_MAX_BYTECODE];
    lumi_value      consts[LUMI_MAX_CONSTS];
    lumi_program    program;
    lumi_runtime    runtime;
} lumi_api_workspace;

void lumi_api_init(lumi_api_workspace* ws, lumi_log_fn log, void* log_user);
int  lumi_api_compile(lumi_api_workspace* ws, const char* src, lumi_u32 len, const lumi_compile_options* opt, lumi_compile_stats* stats);
int  lumi_api_run(lumi_api_workspace* ws, const char* entry_name);
int  lumi_api_compile_and_run(lumi_api_workspace* ws, const char* src, lumi_u32 len, const char* entry_name);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_API_H */
