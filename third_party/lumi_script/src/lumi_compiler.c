#include "lumi_compiler.h"
#include "lumi_semantics.h"

void lumi_compile_options_default(lumi_compile_options* opt)
{
    if (opt == 0) return;
    opt->parse_mode = (lumi_u8)LUMI_PARSE_FORGIVING;
    opt->log = 0;
    opt->log_user = 0;
    opt->errors = 0;
}

int lumi_compile_source(const char* src,
                        lumi_u32 len,
                        lumi_token* tokens,
                        lumi_u16 tokens_cap,
                        lumi_program* program,
                        const lumi_compile_options* options,
                        lumi_compile_stats* stats)
{
    lumi_u16 token_count;
    lumi_parser parser;
    lumi_compile_options local_options;
    lumi_semantics_options sem_opt;
    lumi_semantics_result sem_result;
    int rc;
    if (src == 0 || tokens == 0 || program == 0) return LUMI_ERR_BAD_ARG;
    if (options == 0) {
        lumi_compile_options_default(&local_options);
    } else {
        local_options = *options;
    }
    lumi_program_reset(program);
    rc = lumi_lex_all(src, len, tokens, tokens_cap, &token_count);
    if (rc != LUMI_OK) return rc;
    lumi_parser_init(&parser, tokens, token_count, &program->ast, local_options.log, local_options.log_user);
    lumi_parser_set_mode(&parser, local_options.parse_mode);
    rc = lumi_parse(&parser);
    if (rc != LUMI_OK) return rc;
    lumi_semantics_options_default(&sem_opt);
    sem_opt.strict = (local_options.parse_mode == (lumi_u8)LUMI_PARSE_STRICT) ? 1u : 0u;
    sem_opt.errors = local_options.errors;
    rc = lumi_semantics_analyze(&program->ast, &program->symbols, &sem_opt, &sem_result);
    if (rc != LUMI_OK) return rc;
    rc = lumi_ir_from_ast(&program->ir, &program->ast);
    if (rc != LUMI_OK) return rc;
    rc = lumi_bytecode_from_ir(&program->bytecode, &program->ir, &program->ast, &program->symbols);
    if (rc != LUMI_OK) return rc;
    if (stats != 0) {
        stats->token_count = token_count;
        stats->node_count = program->ast.nodes_len;
        stats->symbol_count = program->symbols.len;
        stats->ir_count = program->ir.len;
        stats->bytecode_count = program->bytecode.len;
    }
    return LUMI_OK;
}
