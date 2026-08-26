#include "sldsl_internal.h"

int sldsl_build_default_registry(SlDslRegistry *registry)
{
    if (registry == 0) return SLDSL_ERR;
    sldsl_registry_init_builtins(registry);
    return SLDSL_OK;
}

int sldsl_build_program(const SlDslRegistry *registry, const char *source, const SlDslParseOptions *options, SlDslAst *ast, SlDslProgram *program, SlDslDiagList *diags)
{
    int rc;
    if (registry == 0 || source == 0 || ast == 0 || program == 0) return SLDSL_ERR;
    rc = sldsl_parse_source(registry, source, "<source>", options, ast, diags);
    if (rc != SLDSL_OK) return rc;
    return sldsl_bytecode_compile_ast(ast, program);
}

int sldsl_build_binary(const SlDslRegistry *registry, const char *source, const SlDslParseOptions *options, SlDslAst *ast, SlDslProgram *program, SlDslDiagList *diags, unsigned char *buffer, int capacity, int *out_size)
{
    int rc;
    if (buffer == 0 || capacity <= 0 || out_size == 0) return SLDSL_ERR;
    *out_size = 0;
    rc = sldsl_build_program(registry, source, options, ast, program, diags);
    if (rc != SLDSL_OK) return rc;
    return sldsl_program_serialize_binary(program, buffer, capacity, out_size);
}

void sldsl_hot_reload_init(SlDslHotReload *hot)
{
    if (hot == 0) return;
    sldsl_zero(hot, (int)sizeof(*hot));
    hot->last_status = SLDSL_OK;
}

int sldsl_hot_reload_try(const SlDslRegistry *registry, const char *source, const SlDslParseOptions *options, SlDslAst *active_ast, SlDslProgram *active_program, SlDslDiagList *diags, SlDslHotReload *hot)
{
    int rc;
    if (registry == 0 || source == 0 || active_ast == 0 || active_program == 0 || hot == 0) return SLDSL_ERR;
    rc = sldsl_build_program(registry, source, options, &hot->staged_ast, &hot->staged_program, diags);
    hot->last_status = rc;
    if (rc != SLDSL_OK) return rc;
    *active_ast = hot->staged_ast;
    *active_program = hot->staged_program;
    hot->has_staged = 1;
    return SLDSL_OK;
}
