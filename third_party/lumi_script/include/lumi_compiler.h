#ifndef LUMI_COMPILER_H
#define LUMI_COMPILER_H

#include "lumi_parser.h"
#include "lumi_program.h"
#include "lumi_error.h"
#include "lumi_semantics.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_compile_options {
    lumi_u8     parse_mode;
    lumi_log_fn log;
    void*       log_user;
    lumi_error_sink* errors;
} lumi_compile_options;

typedef struct lumi_compile_stats {
    lumi_u16 token_count;
    lumi_u16 node_count;
    lumi_u16 symbol_count;
    lumi_u16 ir_count;
    lumi_u16 bytecode_count;
} lumi_compile_stats;

void lumi_compile_options_default(lumi_compile_options* opt);
int  lumi_compile_source(const char* src,
                         lumi_u32 len,
                         lumi_token* tokens,
                         lumi_u16 tokens_cap,
                         lumi_program* program,
                         const lumi_compile_options* options,
                         lumi_compile_stats* stats);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_COMPILER_H */
