#ifndef LUMI_CLI_H
#define LUMI_CLI_H

#include "lumi_transpiler.h"
#include "lumi_compiler.h"
#include "lumi_stdlib.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_cli_io {
    lumi_log_fn       out;
    void*             out_user;
    lumi_read_file_fn read_file;
    void*             read_file_user;
} lumi_cli_io;

typedef struct lumi_cli_buffers {
    lumi_token*      tokens;
    lumi_u16         tokens_cap;
    lumi_node*       nodes;
    lumi_u16         nodes_cap;
    lumi_list_node*  lists;
    lumi_u16         lists_cap;
    lumi_symbol*     symbols;
    lumi_u16         symbols_cap;
    lumi_ir_instr*   ir;
    lumi_u16         ir_cap;
    lumi_bc_instr*   code;
    lumi_u16         code_cap;
    lumi_value*      consts;
    lumi_u16         consts_cap;
    char*            file_buf;
    lumi_u32         file_buf_cap;
} lumi_cli_buffers;

int lumi_cli_run(int argc,
                 const char** argv,
                 const lumi_cli_io* io,
                 const lumi_cli_buffers* bufs,
                 lumi_runtime* rt);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_CLI_H */
