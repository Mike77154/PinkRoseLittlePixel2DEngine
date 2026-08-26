#include "lumi_api.h"

void lumi_api_init(lumi_api_workspace* ws, lumi_log_fn log, void* log_user)
{
    lumi_program_buffers b;
    if (ws == 0) return;
    b.nodes = ws->nodes;
    b.nodes_cap = (lumi_u16)LUMI_MAX_NODES;
    b.lists = ws->lists;
    b.lists_cap = (lumi_u16)LUMI_MAX_LIST_NODES;
    b.symbols = ws->symbols;
    b.symbols_cap = (lumi_u16)LUMI_MAX_SYMBOLS;
    b.ir = ws->ir;
    b.ir_cap = (lumi_u16)LUMI_MAX_IR;
    b.code = ws->code;
    b.code_cap = (lumi_u16)LUMI_MAX_BYTECODE;
    b.consts = ws->consts;
    b.consts_cap = (lumi_u16)LUMI_MAX_CONSTS;
    lumi_program_init(&ws->program, &b);
    lumi_rt_init(&ws->runtime, log, log_user);
    lumi_stdlib_install(&ws->runtime, 0);
}

int lumi_api_compile(lumi_api_workspace* ws, const char* src, lumi_u32 len, const lumi_compile_options* opt, lumi_compile_stats* stats)
{
    int rc;
    if (ws == 0) return LUMI_ERR_BAD_ARG;
    rc = lumi_compile_source(src, len, ws->tokens, (lumi_u16)LUMI_MAX_TOKENS, &ws->program, opt, stats);
    if (rc != LUMI_OK) return rc;
    lumi_rt_mount(&ws->runtime, &ws->program);
    return LUMI_OK;
}

int lumi_api_run(lumi_api_workspace* ws, const char* entry_name)
{
    if (ws == 0) return LUMI_ERR_BAD_ARG;
    return lumi_rt_run(&ws->runtime, lumi_slice_from_cstr(entry_name));
}

int lumi_api_compile_and_run(lumi_api_workspace* ws, const char* src, lumi_u32 len, const char* entry_name)
{
    int rc;
    rc = lumi_api_compile(ws, src, len, 0, 0);
    if (rc != LUMI_OK) return rc;
    return lumi_api_run(ws, entry_name);
}
