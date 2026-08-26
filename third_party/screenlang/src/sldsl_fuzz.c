#include "sldsl_internal.h"

static SlDslRegistry fuzz_registry;
static SlDslAst fuzz_ast;
static SlDslDiagList fuzz_diags;

static unsigned int fuzz_next(unsigned int *seed)
{
    *seed = (*seed * 1103515245u) + 12345u;
    return *seed;
}

static void fuzz_append(char *dst, int dst_size, const char *src)
{
    char tmp[SLDSL_LINE_SIZE];
    sldsl_copy(tmp, SLDSL_LINE_SIZE, dst);
    sldsl_join2(dst, dst_size, tmp, src);
}

int sldsl_fuzz_smoke(int iterations, SlDslEmitFn emit, void *user)
{
    int i;
    unsigned int seed;
    SlDslParseOptions options;
    char src[SLDSL_LINE_SIZE];
    int rc;
    if (iterations < 0) iterations = 0;
    sldsl_registry_init_builtins(&fuzz_registry);
    sldsl_parse_options_default(&options);
    options.parse_mode = SLDSL_PARSE_AUTO;
    seed = 0x5A17u;
    for (i = 0; i < iterations; ++i) {
        src[0] = '\0';
        fuzz_append(src, SLDSL_LINE_SIZE, "screen fuzz:\n");
        if ((fuzz_next(&seed) & 1u) != 0u) fuzz_append(src, SLDSL_LINE_SIZE, "    vbox:\n        text \"A\"\n");
        else fuzz_append(src, SLDSL_LINE_SIZE, "vbox:\ntext \"A\"\nend 2\n");
        sldsl_diag_init(&fuzz_diags);
        rc = sldsl_parse_source(&fuzz_registry, src, "<fuzz>", &options, &fuzz_ast, &fuzz_diags);
        if (rc != SLDSL_OK) {
            sldsl_emit(emit, user, "fuzz parse failed\n");
            return rc;
        }
    }
    sldsl_emit(emit, user, "fuzz ok\n");
    return SLDSL_OK;
}
