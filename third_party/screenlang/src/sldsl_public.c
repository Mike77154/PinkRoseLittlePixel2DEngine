#include "sldsl_internal.h"
#include "sldsl/public.h"

typedef struct SlDslPublicWorkspaceImpl {
    SlDslRegistry registry;
    SlDslAst ast;
    SlDslProgram program;
    SlDslDiagList diags;
    SlDslParseOptions options;
    int compiled;
} SlDslPublicWorkspaceImpl;

static SlDslPublicWorkspaceImpl *as_ws(void *workspace, int workspace_size)
{
    if (workspace == 0) return 0;
    if (workspace_size < (int)sizeof(SlDslPublicWorkspaceImpl)) return 0;
    return (SlDslPublicWorkspaceImpl *)workspace;
}

int sldsl_public_workspace_size(void)
{
    return (int)sizeof(SlDslPublicWorkspaceImpl);
}

int sldsl_public_compile(void *workspace, int workspace_size, const char *source, int parse_mode, SlDslPublicEmitFn diag_emit, void *diag_user)
{
    SlDslPublicWorkspaceImpl *ws;
    int rc;
    ws = as_ws(workspace, workspace_size);
    if (ws == 0 || source == 0) return SLDSL_PUBLIC_ERR;
    sldsl_zero(ws, (int)sizeof(*ws));
    sldsl_registry_init_builtins(&ws->registry);
    sldsl_parse_options_default(&ws->options);
    if (parse_mode == SLDSL_PUBLIC_PARSE_DECLARATIVE) ws->options.parse_mode = SLDSL_PARSE_DECLARATIVE;
    else if (parse_mode == SLDSL_PUBLIC_PARSE_AUTO) ws->options.parse_mode = SLDSL_PARSE_AUTO;
    else ws->options.parse_mode = SLDSL_PARSE_INDENTED;
    sldsl_diag_init(&ws->diags);
    rc = sldsl_build_program(&ws->registry, source, &ws->options, &ws->ast, &ws->program, &ws->diags);
    if (diag_emit != 0) sldsl_dump_diags(&ws->diags, (SlDslEmitFn)diag_emit, diag_user);
    if (rc == SLDSL_OK) ws->compiled = 1;
    return rc;
}

int sldsl_public_dump_ast(void *workspace, SlDslPublicEmitFn emit, void *user)
{
    SlDslPublicWorkspaceImpl *ws;
    ws = as_ws(workspace, sldsl_public_workspace_size());
    if (ws == 0 || emit == 0 || !ws->compiled) return SLDSL_PUBLIC_ERR;
    sldsl_dump_ast(&ws->registry, &ws->ast, (SlDslEmitFn)emit, user);
    return SLDSL_PUBLIC_OK;
}

int sldsl_public_dump_bytecode(void *workspace, SlDslPublicEmitFn emit, void *user)
{
    SlDslPublicWorkspaceImpl *ws;
    ws = as_ws(workspace, sldsl_public_workspace_size());
    if (ws == 0 || emit == 0 || !ws->compiled) return SLDSL_PUBLIC_ERR;
    sldsl_dump_program(&ws->program, (SlDslEmitFn)emit, user);
    return SLDSL_PUBLIC_OK;
}
