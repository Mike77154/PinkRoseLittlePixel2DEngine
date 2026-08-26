#include "sldsl_internal.h"

void sldsl_warper_init(SlDslWarper *warper)
{
    if (warper == 0) return;
    sldsl_parse_options_default(&warper->options);
    sldsl_registry_init_builtins(&warper->registry);
}

int sldsl_warper_parse(SlDslWarper *warper, const char *source, const char *source_name, SlDslAst *ast, SlDslDiagList *diags)
{
    if (warper == 0) return SLDSL_ERR;
    return sldsl_parse_source(&warper->registry, source, source_name, &warper->options, ast, diags);
}
