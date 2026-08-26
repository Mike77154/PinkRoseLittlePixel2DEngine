#include "sldsl_internal.h"

static SlDslApi sldsl_api_state = {
    SLDSL_VERSION_MAJOR,
    SLDSL_VERSION_MINOR,
    SLDSL_VERSION_PATCH,
    (int)sizeof(SlDslNode),
    (int)sizeof(SlDslClause)
};

const SlDslApi *sldsl_api(void)
{
    return &sldsl_api_state;
}

void sldsl_parse_options_default(SlDslParseOptions *options)
{
    if (options == 0) return;
    options->strict_unknown_statement = 0;
    options->strict_unknown_property = 0;
    options->strict_repeated_property = 1;
    options->strict_children_mode = 1;
    options->allow_raw_lines = 1;
    options->parse_mode = SLDSL_PARSE_INDENTED;
    options->max_line_length = SLDSL_LINE_SIZE - 1;
    options->strict_no_python = 0;
    options->strict_portable_actions = 0;
    options->strict_simple_conditions = 0;
}

void sldsl_parse_options_renpy_subset(SlDslParseOptions *options)
{
    if (options == 0) return;
    sldsl_parse_options_default(options);
    options->strict_unknown_statement = 1;
    options->strict_unknown_property = 1;
    options->strict_repeated_property = 1;
    options->strict_children_mode = 1;
    options->allow_raw_lines = 0;
    options->parse_mode = SLDSL_PARSE_AUTO;
    options->strict_no_python = 1;
    options->strict_portable_actions = 1;
    options->strict_simple_conditions = 1;
}

int sldsl_parse_and_validate(const SlDslRegistry *registry, const char *source, const char *source_name, const SlDslParseOptions *options, SlDslAst *ast, SlDslDiagList *diags)
{
    return sldsl_parse_source(registry, source, source_name, options, ast, diags);
}
