#include "screenlang_dsl.h"
#include <string.h>

static char g_source[SLDSL_IO_MAX_FILE_SIZE];
static SlDslRegistry g_registry;
static SlDslAst g_ast;
static SlDslProgram g_program;
static SlDslDiagList g_diags;
static SlDslParseOptions g_options;
static int g_fd = 1;

static void emit_fd(void *user, const char *text)
{
    int *fd;
    fd = (int *)user;
    if (fd != 0) sldsl_io_write_all(*fd, text);
}

static void out_indent(const SlDslAst *ast, int node_index)
{
    int d;
    int i;
    d = 0;
    if (ast != 0 && node_index >= 0 && node_index < ast->node_count) d = ast->nodes[node_index].depth - 1;
    for (i = 0; i < d; ++i) sldsl_io_write_all(g_fd, "  ");
}

static int local_eq(const char *a, const char *b)
{
    if (a == 0 || b == 0) return 0;
    return strcmp(a, b) == 0;
}

static void screen_begin(void *user, const SlDslAst *ast, int node_index, const char *name, const char *params)
{
    (void)user;
    out_indent(ast, node_index);
    sldsl_io_write_all(g_fd, "SCREEN ");
    sldsl_io_write_all(g_fd, name);
    if (params != 0 && params[0] != '\0') {
        sldsl_io_write_all(g_fd, "(");
        sldsl_io_write_all(g_fd, params);
        sldsl_io_write_all(g_fd, ")");
    }
    sldsl_io_write_all(g_fd, "\n");
}

static void screen_end(void *user, const SlDslAst *ast, int node_index, const char *name)
{
    (void)user;
    out_indent(ast, node_index);
    sldsl_io_write_all(g_fd, "END_SCREEN ");
    sldsl_io_write_all(g_fd, name);
    sldsl_io_write_all(g_fd, "\n");
}

static void displayable_begin(void *user, const SlDslAst *ast, int node_index, const char *name)
{
    (void)user;
    out_indent(ast, node_index);
    sldsl_io_write_all(g_fd, "CREATE ");
    sldsl_io_write_all(g_fd, name != 0 ? name : "");
    sldsl_io_write_all(g_fd, "\n");
}

static void displayable_end(void *user, const SlDslAst *ast, int node_index, const char *name)
{
    (void)user;
    out_indent(ast, node_index);
    sldsl_io_write_all(g_fd, "END ");
    sldsl_io_write_all(g_fd, name != 0 ? name : "");
    sldsl_io_write_all(g_fd, "\n");
}

static void property_cb(void *user, const SlDslAst *ast, int node_index, const char *key, const char *value)
{
    (void)user;
    out_indent(ast, node_index);
    sldsl_io_write_all(g_fd, "  SET ");
    sldsl_io_write_all(g_fd, key);
    sldsl_io_write_all(g_fd, " = ");
    sldsl_io_write_all(g_fd, value);
    sldsl_io_write_all(g_fd, "\n");
}

static void use_cb(void *user, const SlDslAst *ast, int node_index, const char *target, int has_block)
{
    (void)user;
    (void)has_block;
    out_indent(ast, node_index);
    sldsl_io_write_all(g_fd, "USE ");
    sldsl_io_write_all(g_fd, target);
    sldsl_io_write_all(g_fd, "\n");
}

static void action_cb(void *user, const SlDslAst *ast, int node_index, const char *owner, const char *action_expr)
{
    (void)user;
    out_indent(ast, node_index);
    sldsl_io_write_all(g_fd, "  ACTION ");
    sldsl_io_write_all(g_fd, owner);
    sldsl_io_write_all(g_fd, " -> ");
    sldsl_io_write_all(g_fd, action_expr);
    sldsl_io_write_all(g_fd, "\n");
}

static int eval_bool(void *user, const char *expr, const SlDslAst *ast, int node_index)
{
    (void)user;
    (void)ast;
    (void)node_index;
    if (expr != 0 && (local_eq(expr, "False") || local_eq(expr, "0"))) return 0;
    return 1;
}

int main(int argc, char **argv)
{
    int read_len;
    int rc;
    SlDslUiCallbacks ui;
    SlDslEvalCallbacks eval;
    if (argc < 2) {
        sldsl_io_write_all(2, "usage: fake_renderer input.screen\n");
        return 2;
    }
    if (sldsl_io_read_all(argv[1], g_source, SLDSL_IO_MAX_FILE_SIZE, &read_len) != SLDSL_OK) return 1;
    sldsl_registry_init_builtins(&g_registry);
    sldsl_parse_options_default(&g_options);
    g_options.parse_mode = SLDSL_PARSE_AUTO;
    sldsl_diag_init(&g_diags);
    rc = sldsl_build_program(&g_registry, g_source, &g_options, &g_ast, &g_program, &g_diags);
    sldsl_dump_diags(&g_diags, emit_fd, &g_fd);
    if (rc != SLDSL_OK) return 1;
    memset(&ui, 0, sizeof(ui));
    memset(&eval, 0, sizeof(eval));
    ui.screen_begin = screen_begin;
    ui.screen_end = screen_end;
    ui.displayable_begin = displayable_begin;
    ui.displayable_end = displayable_end;
    ui.property = property_cb;
    ui.use_screen = use_cb;
    ui.action = action_cb;
    eval.eval_bool = eval_bool;
    return sldsl_execute_ui(&g_ast, &ui, 0, &eval, 0) == SLDSL_OK ? 0 : 1;
}
