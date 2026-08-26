#include "sldsl_internal.h"

static char g_source[SLDSL_IO_MAX_FILE_SIZE];
static unsigned char g_binary[SLDSL_COOK_MAX_BINARY_SIZE];
static SlDslRegistry g_registry;
static SlDslAst g_ast;
static SlDslProgram g_program;
static SlDslDiagList g_diags;
static SlDslBindTable g_bindings;
static SlDslStyleTable g_styles;
static SlDslLayout g_layout;
static SlDslScreenVars g_screen_vars;
static SlDslActionDispatch g_action_dispatch;
static SlDslParseOptions g_options;
static int g_stdout_fd = 1;
static int g_stderr_fd = 2;

static void emit_fd(void *user, const char *text)
{
    int *fd;
    fd = (int *)user;
    if (fd == 0) return;
    sldsl_io_write_all(*fd, text);
}

static int parse_nonneg_int(const char *s, int *out)
{
    int i;
    int v;
    if (out != 0) *out = 0;
    if (s == 0 || s[0] == '\0') return 0;
    v = 0;
    for (i = 0; s[i] != '\0'; ++i) {
        if (s[i] < '0' || s[i] > '9') return 0;
        v = v * 10 + (s[i] - '0');
    }
    if (out != 0) *out = v;
    return 1;
}

static void emit_usage(const char *name)
{
    sldsl_io_write_all(2, "usage: ");
    sldsl_io_write_all(2, name != 0 ? name : "sldsl_cli");
    sldsl_io_write_all(2, " [--registry] [--bindings] [--styles] [--layout] [--strict] [--renpy-subset] [--indent|--decl|--auto] [--transpile] [--json] [--bytecode] [--serialize out.sbc] [--cook out.sld5] [--run] [--ui-run] [--compile-only] input.screen\n");
    sldsl_io_write_all(2, "       ");
    sldsl_io_write_all(2, name != 0 ? name : "sldsl_cli");
    sldsl_io_write_all(2, " --fuzz N\n");
}


static const char *cli_symbol_kind_name(int kind)
{
    if (kind == SLDSL_SYMBOL_SCREEN) return "SCREEN";
    if (kind == SLDSL_SYMBOL_STYLE) return "STYLE";
    if (kind == SLDSL_SYMBOL_STMT) return "STMT";
    if (kind == SLDSL_SYMBOL_PROP) return "PROP";
    if (kind == SLDSL_SYMBOL_RUNTIME) return "RUNTIME";
    if (kind == SLDSL_SYMBOL_PARAM) return "PARAM";
    if (kind == SLDSL_SYMBOL_VARIABLE) return "VARIABLE";
    if (kind == SLDSL_SYMBOL_ACTION) return "ACTION";
    return "NONE";
}

static void dump_bindings_cli(const SlDslBindTable *table)
{
    int i;
    const SlDslBinding *b;
    const SlDslSymbol *sym;
    if (table == 0) return;
    for (i = 0; i < table->binding_count; ++i) {
        b = &table->bindings[i];
        if (b->symbol_index < 0 || b->symbol_index >= table->symtab.symbol_count) continue;
        sym = &table->symtab.symbols[b->symbol_index];
        sldsl_io_write_all(g_stdout_fd, "binding node=");
        sldsl_emit_int(emit_fd, &g_stdout_fd, b->node_index);
        sldsl_io_write_all(g_stdout_fd, " kind=");
        sldsl_io_write_all(g_stdout_fd, cli_symbol_kind_name(b->kind));
        sldsl_io_write_all(g_stdout_fd, " name=");
        sldsl_io_write_all(g_stdout_fd, sym->name);
        sldsl_io_write_all(g_stdout_fd, "\n");
    }
}

static void register_demo_custom(SlDslRegistry *r)
{
    sldsl_register_displayable(r, "panel", SLDSL_CHILDREN_MANY, 0, 0);
    sldsl_spec_add_positional(r, "panel", "title");
    sldsl_spec_add_property_group(r, "panel", "position", "");
    sldsl_spec_add_property(r, "panel", "icon");
    sldsl_spec_add_property(r, "panel", "theme");

    sldsl_register_displayable(r, "badge", SLDSL_CHILDREN_NONE, 0, 0);
    sldsl_spec_add_positional(r, "badge", "label");
    sldsl_spec_add_property_group(r, "badge", "position", "");
    sldsl_spec_add_property_group(r, "badge", "text", "");
    sldsl_spec_add_property(r, "badge", "pulse");
}

static void ui_screen_begin(void *user, const SlDslAst *ast, int node_index, const char *name, const char *params)
{
    int *fd;
    const SlDslNode *n;
    fd = (int *)user;
    n = &ast->nodes[node_index];
    sldsl_emit_indent(emit_fd, fd, n->depth - 1);
    sldsl_io_write_all(*fd, "ui.screen_begin ");
    sldsl_io_write_all(*fd, name);
    if (params != 0 && params[0] != '\0') {
        sldsl_io_write_all(*fd, " params=");
        sldsl_io_write_all(*fd, params);
    }
    sldsl_io_write_all(*fd, "\n");
}

static void ui_screen_end(void *user, const SlDslAst *ast, int node_index, const char *name)
{
    int *fd;
    const SlDslNode *n;
    fd = (int *)user;
    n = &ast->nodes[node_index];
    sldsl_emit_indent(emit_fd, fd, n->depth - 1);
    sldsl_io_write_all(*fd, "ui.screen_end ");
    sldsl_io_write_all(*fd, name);
    sldsl_io_write_all(*fd, "\n");
}

static void ui_displayable_begin(void *user, const SlDslAst *ast, int node_index, const char *name)
{
    int *fd;
    const SlDslNode *n;
    fd = (int *)user;
    n = &ast->nodes[node_index];
    sldsl_emit_indent(emit_fd, fd, n->depth - 1);
    sldsl_io_write_all(*fd, "ui.begin ");
    sldsl_io_write_all(*fd, name != 0 ? name : "");
    sldsl_io_write_all(*fd, "\n");
}

static void ui_displayable_end(void *user, const SlDslAst *ast, int node_index, const char *name)
{
    int *fd;
    const SlDslNode *n;
    fd = (int *)user;
    n = &ast->nodes[node_index];
    sldsl_emit_indent(emit_fd, fd, n->depth - 1);
    sldsl_io_write_all(*fd, "ui.end ");
    sldsl_io_write_all(*fd, name != 0 ? name : "");
    sldsl_io_write_all(*fd, "\n");
}

static void ui_property(void *user, const SlDslAst *ast, int node_index, const char *key, const char *value)
{
    int *fd;
    const SlDslNode *n;
    fd = (int *)user;
    n = &ast->nodes[node_index];
    sldsl_emit_indent(emit_fd, fd, n->depth);
    sldsl_io_write_all(*fd, "ui.prop ");
    sldsl_io_write_all(*fd, key);
    sldsl_io_write_all(*fd, "=");
    sldsl_io_write_all(*fd, value);
    sldsl_io_write_all(*fd, "\n");
}

static void ui_default_var(void *user, const SlDslAst *ast, int node_index, const char *name, const char *value)
{
    int *fd;
    const SlDslNode *n;
    fd = (int *)user;
    n = &ast->nodes[node_index];
    sldsl_emit_indent(emit_fd, fd, n->depth - 1);
    sldsl_io_write_all(*fd, "ui.default ");
    sldsl_io_write_all(*fd, name);
    sldsl_io_write_all(*fd, "=");
    sldsl_io_write_all(*fd, value);
    sldsl_io_write_all(*fd, "\n");
}

static void ui_use_screen(void *user, const SlDslAst *ast, int node_index, const char *target, int has_block)
{
    int *fd;
    const SlDslNode *n;
    fd = (int *)user;
    n = &ast->nodes[node_index];
    (void)has_block;
    sldsl_emit_indent(emit_fd, fd, n->depth - 1);
    sldsl_io_write_all(*fd, "ui.use ");
    sldsl_io_write_all(*fd, target);
    sldsl_io_write_all(*fd, "\n");
}

static void ui_condition_begin(void *user, const SlDslAst *ast, int node_index, const char *kind, const char *expr, int active)
{
    int *fd;
    const SlDslNode *n;
    fd = (int *)user;
    n = &ast->nodes[node_index];
    sldsl_emit_indent(emit_fd, fd, n->depth - 1);
    sldsl_io_write_all(*fd, "ui.condition_begin ");
    sldsl_io_write_all(*fd, kind != 0 ? kind : "condition");
    if (expr != 0 && expr[0] != '\0') {
        sldsl_io_write_all(*fd, " expr=");
        sldsl_io_write_all(*fd, expr);
    }
    sldsl_io_write_all(*fd, " active=");
    sldsl_emit_int(emit_fd, fd, active ? 1 : 0);
    sldsl_io_write_all(*fd, "\n");
}

static void ui_condition_end(void *user, const SlDslAst *ast, int node_index, const char *kind, const char *expr, int active)
{
    int *fd;
    const SlDslNode *n;
    fd = (int *)user;
    n = &ast->nodes[node_index];
    (void)expr;
    sldsl_emit_indent(emit_fd, fd, n->depth - 1);
    sldsl_io_write_all(*fd, "ui.condition_end ");
    sldsl_io_write_all(*fd, kind != 0 ? kind : "condition");
    sldsl_io_write_all(*fd, " active=");
    sldsl_emit_int(emit_fd, fd, active ? 1 : 0);
    sldsl_io_write_all(*fd, "\n");
}

static void ui_action(void *user, const SlDslAst *ast, int node_index, const char *owner, const char *action_expr)
{
    int *fd;
    const SlDslNode *n;
    fd = (int *)user;
    n = &ast->nodes[node_index];
    sldsl_emit_indent(emit_fd, fd, n->depth);
    sldsl_io_write_all(*fd, "ui.action ");
    sldsl_io_write_all(*fd, owner);
    sldsl_io_write_all(*fd, " -> ");
    sldsl_io_write_all(*fd, action_expr);
    sldsl_io_write_all(*fd, "\n");
}

static void emit_screen_vars_cli(int *fd)
{
    int i;
    if (fd == 0) return;
    for (i = 0; i < g_screen_vars.var_count; ++i) {
        if (!g_screen_vars.vars[i].is_set) continue;
        sldsl_io_write_all(*fd, "ui.var ");
        sldsl_io_write_all(*fd, g_screen_vars.vars[i].name);
        sldsl_io_write_all(*fd, "=");
        sldsl_io_write_all(*fd, g_screen_vars.vars[i].value);
        sldsl_io_write_all(*fd, "\n");
    }
}

static int ui_dispatch_action(void *user, const SlDslAst *ast, int node_index, const char *owner, const char *action_expr, const SlDslAction *action)
{
    int *fd;
    int i;
    int rc;
    fd = (int *)user;
    if (fd == 0) return SLDSL_ERR;
    if (action != 0) {
        sldsl_io_write_all(*fd, "ui.dispatch ");
        sldsl_io_write_all(*fd, action->name);
        sldsl_io_write_all(*fd, " argc=");
        sldsl_emit_int(emit_fd, fd, action->arg_count);
        for (i = 0; i < action->arg_count; ++i) {
            sldsl_io_write_all(*fd, " arg");
            sldsl_emit_int(emit_fd, fd, i);
            sldsl_io_write_all(*fd, "=");
            if (action->arg_keys[i][0] != '\0') {
                sldsl_io_write_all(*fd, action->arg_keys[i]);
                sldsl_io_write_all(*fd, ":");
            }
            sldsl_io_write_all(*fd, action->arg_values[i]);
        }
        sldsl_io_write_all(*fd, "\n");
    } else {
        sldsl_io_write_all(*fd, "ui.dispatch_raw ");
        sldsl_io_write_all(*fd, action_expr != 0 ? action_expr : "");
        sldsl_io_write_all(*fd, "\n");
    }
    rc = sldsl_action_dispatch_expr(&g_action_dispatch, ast, node_index, owner, action_expr);
    sldsl_io_write_all(*fd, "ui.dispatch_status=");
    sldsl_emit_int(emit_fd, fd, rc);
    sldsl_io_write_all(*fd, "\n");
    emit_screen_vars_cli(fd);
    return rc;
}

static int eval_bool_cli(void *user, const char *expr, const SlDslAst *ast, int node_index)
{
    (void)user;
    (void)ast;
    (void)node_index;
    if (expr == 0 || expr[0] == '\0') return 1;
    if (sldsl_eq(expr, "False") || sldsl_eq(expr, "false") || sldsl_eq(expr, "0")) return 0;
    return 1;
}

static int eval_for_count_cli(void *user, const char *var_name, const char *iter_expr, const SlDslAst *ast, int node_index)
{
    (void)user;
    (void)var_name;
    (void)ast;
    (void)node_index;
    if (iter_expr != 0 && sldsl_eq(iter_expr, "items")) return 2;
    return 1;
}

static void eval_set_loop_cli(void *user, const char *var_name, const char *iter_expr, int index, int count)
{
    int *fd;
    fd = (int *)user;
    sldsl_io_write_all(*fd, "loop ");
    sldsl_io_write_all(*fd, var_name);
    sldsl_io_write_all(*fd, " in ");
    sldsl_io_write_all(*fd, iter_expr);
    sldsl_io_write_all(*fd, " index=");
    sldsl_emit_int(emit_fd, fd, index);
    sldsl_io_write_all(*fd, "/");
    sldsl_emit_int(emit_fd, fd, count);
    sldsl_io_write_all(*fd, "\n");
}

static void eval_default_var_cli(void *user, const char *name, const char *value_expr)
{
    (void)user;
    sldsl_screen_vars_apply_default(&g_screen_vars, name, value_expr);
}

int main(int argc, char **argv)
{
    int i;
    int read_len;
    int dump_registry;
    int dump_bindings;
    int dump_styles;
    int dump_layout;
    int dump_transpile;
    int dump_bytecode;
    int dump_run;
    int dump_json;
    int dump_ui_run;
    int compile_only;
    int fuzz_iterations;
    int rc;
    int bin_size;
    const char *path;
    const char *serialize_path;
    const char *cook_path;
    SlDslUiCallbacks ui;
    SlDslEvalCallbacks eval;

    if (argc < 2) {
        emit_usage(argc > 0 ? argv[0] : "sldsl_cli");
        return 2;
    }

    dump_registry = 0;
    dump_bindings = 0;
    dump_styles = 0;
    dump_layout = 0;
    dump_transpile = 0;
    dump_bytecode = 0;
    dump_run = 0;
    dump_json = 0;
    dump_ui_run = 0;
    compile_only = 0;
    fuzz_iterations = -1;
    path = 0;
    serialize_path = 0;
    cook_path = 0;
    sldsl_parse_options_default(&g_options);
    g_options.strict_unknown_statement = 0;
    g_options.strict_unknown_property = 0;

    for (i = 1; i < argc; ++i) {
        if (sldsl_eq(argv[i], "--registry")) dump_registry = 1;
        else if (sldsl_eq(argv[i], "--bindings")) dump_bindings = 1;
        else if (sldsl_eq(argv[i], "--styles")) dump_styles = 1;
        else if (sldsl_eq(argv[i], "--layout")) dump_layout = 1;
        else if (sldsl_eq(argv[i], "--transpile")) dump_transpile = 1;
        else if (sldsl_eq(argv[i], "--bytecode")) dump_bytecode = 1;
        else if (sldsl_eq(argv[i], "--run")) dump_run = 1;
        else if (sldsl_eq(argv[i], "--ui-run")) dump_ui_run = 1;
        else if (sldsl_eq(argv[i], "--json")) dump_json = 1;
        else if (sldsl_eq(argv[i], "--compile-only")) compile_only = 1;
        else if (sldsl_eq(argv[i], "--indent")) g_options.parse_mode = SLDSL_PARSE_INDENTED;
        else if (sldsl_eq(argv[i], "--decl")) g_options.parse_mode = SLDSL_PARSE_DECLARATIVE;
        else if (sldsl_eq(argv[i], "--auto")) g_options.parse_mode = SLDSL_PARSE_AUTO;
        else if (sldsl_eq(argv[i], "--renpy-subset")) sldsl_parse_options_renpy_subset(&g_options);
        else if (sldsl_eq(argv[i], "--serialize")) {
            if (i + 1 >= argc) {
                emit_usage(argc > 0 ? argv[0] : "sldsl_cli");
                return 2;
            }
            ++i;
            serialize_path = argv[i];
        } else if (sldsl_eq(argv[i], "--cook")) {
            if (i + 1 >= argc) {
                emit_usage(argc > 0 ? argv[0] : "sldsl_cli");
                return 2;
            }
            ++i;
            cook_path = argv[i];
        } else if (sldsl_eq(argv[i], "--fuzz")) {
            if (i + 1 >= argc || !parse_nonneg_int(argv[i + 1], &fuzz_iterations)) {
                emit_usage(argc > 0 ? argv[0] : "sldsl_cli");
                return 2;
            }
            ++i;
        } else if (sldsl_eq(argv[i], "--strict")) {
            g_options.strict_unknown_statement = 1;
            g_options.strict_unknown_property = 1;
            g_options.allow_raw_lines = 0;
        } else {
            path = argv[i];
        }
    }

    if (fuzz_iterations >= 0) return sldsl_fuzz_smoke(fuzz_iterations, emit_fd, &g_stdout_fd) == SLDSL_OK ? 0 : 1;

    if (path == 0) {
        sldsl_io_write_all(2, "no input path\n");
        return 2;
    }

    rc = sldsl_io_read_all(path, g_source, SLDSL_IO_MAX_FILE_SIZE, &read_len);
    if (rc != SLDSL_OK) {
        sldsl_io_write_all(2, "could not read input\n");
        return 1;
    }

    sldsl_registry_init_builtins(&g_registry);
    register_demo_custom(&g_registry);
    sldsl_diag_init(&g_diags);

    if (dump_registry) sldsl_dump_registry(&g_registry, emit_fd, &g_stdout_fd);

    rc = sldsl_parse_source(&g_registry, g_source, path, &g_options, &g_ast, &g_diags);
    sldsl_dump_diags(&g_diags, emit_fd, &g_stderr_fd);
    if (rc != SLDSL_OK) {
        sldsl_dump_ast(&g_registry, &g_ast, emit_fd, &g_stdout_fd);
        return 1;
    }

    if (dump_bindings) {
        sldsl_diag_init(&g_diags);
        rc = sldsl_bind_ast(&g_registry, &g_ast, &g_bindings, &g_diags);
        sldsl_dump_diags(&g_diags, emit_fd, &g_stderr_fd);
        if (rc != SLDSL_OK) return 1;
        dump_bindings_cli(&g_bindings);
        return 0;
    }

    if (dump_styles) {
        sldsl_diag_init(&g_diags);
        rc = sldsl_style_table_build(&g_ast, &g_styles, &g_diags);
        sldsl_dump_diags(&g_diags, emit_fd, &g_stderr_fd);
        if (rc != SLDSL_OK) return 1;
        sldsl_dump_style_table(&g_styles, emit_fd, &g_stdout_fd);
        return 0;
    }

    if (dump_transpile) {
        sldsl_transpile_renpy(&g_ast, emit_fd, &g_stdout_fd);
        return 0;
    }

    rc = sldsl_bytecode_compile_ast(&g_ast, &g_program);
    if (rc != SLDSL_OK) {
        sldsl_io_write_all(2, "could not compile program\n");
        return 1;
    }

    if (serialize_path != 0) {
        bin_size = 0;
        rc = sldsl_program_serialize_binary(&g_program, g_binary, (int)sizeof(g_binary), &bin_size);
        if (rc != SLDSL_OK || sldsl_io_write_file_binary(serialize_path, g_binary, bin_size) != SLDSL_OK) {
            sldsl_io_write_all(2, "could not serialize program\n");
            return 1;
        }
    }

    if (cook_path != 0) {
        bin_size = 0;
        rc = sldsl_cooked_serialize_binary(&g_ast, &g_program, 0, 0, &bin_size);
        if (rc != SLDSL_OK || bin_size > (int)sizeof(g_binary)) {
            sldsl_io_write_all(2, "cooked binary buffer too small\n");
            return 1;
        }
        rc = sldsl_cooked_serialize_binary(&g_ast, &g_program, g_binary, (int)sizeof(g_binary), &bin_size);
        if (rc != SLDSL_OK || sldsl_io_write_file_binary(cook_path, g_binary, bin_size) != SLDSL_OK) {
            sldsl_io_write_all(2, "could not cook screen binary\n");
            return 1;
        }
    }

    if (dump_layout) {
        SlDslLayoutOptions layout_options;
        sldsl_layout_options_default(&layout_options);
        rc = sldsl_layout_resolve(&g_ast, 0, &layout_options, &g_layout);
        if (rc != SLDSL_OK) {
            sldsl_io_write_all(2, "could not resolve layout\n");
            return 1;
        }
        sldsl_dump_layout(&g_layout, emit_fd, &g_stdout_fd);
        return 0;
    }

    if (compile_only) return 0;

    if (dump_json) {
        sldsl_dump_ast_jsonlike(&g_ast, emit_fd, &g_stdout_fd);
        return 0;
    }

    if (dump_bytecode || dump_run) {
        if (dump_bytecode) sldsl_dump_program(&g_program, emit_fd, &g_stdout_fd);
        if (dump_run) sldsl_runtime_dump_run(&g_ast, &g_program, emit_fd, &g_stdout_fd);
        return 0;
    }

    if (dump_ui_run) {
        sldsl_zero(&ui, (int)sizeof(ui));
        sldsl_zero(&eval, (int)sizeof(eval));
        ui.screen_begin = ui_screen_begin;
        ui.screen_end = ui_screen_end;
        ui.displayable_begin = ui_displayable_begin;
        ui.displayable_end = ui_displayable_end;
        ui.property = ui_property;
        ui.default_var = ui_default_var;
        ui.use_screen = ui_use_screen;
        ui.condition_begin = ui_condition_begin;
        ui.condition_end = ui_condition_end;
        ui.action = ui_action;
        ui.dispatch_action = ui_dispatch_action;
        sldsl_screen_vars_init(&g_screen_vars);
        sldsl_zero(&g_action_dispatch, (int)sizeof(g_action_dispatch));
        g_action_dispatch.screen_vars = &g_screen_vars;
        g_action_dispatch.update_screen_vars = 1;
        eval.unknown_condition_policy = SLDSL_UNKNOWN_CONDITION_TRUE;
        eval.eval_bool = eval_bool_cli;
        eval.eval_for_count = eval_for_count_cli;
        eval.set_loop_index = eval_set_loop_cli;
        eval.default_var = eval_default_var_cli;
        sldsl_execute_ui(&g_ast, &ui, &g_stdout_fd, &eval, &g_stdout_fd);
        return 0;
    }

    sldsl_dump_ast(&g_registry, &g_ast, emit_fd, &g_stdout_fd);
    return 0;
}
