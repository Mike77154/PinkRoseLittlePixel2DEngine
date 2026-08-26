#include "sldsl_internal.h"

static int count_children(const SlDslAst *ast, int node_index)
{
    int count;
    int ch;
    if (ast == 0 || node_index < 0 || node_index >= ast->node_count) return 0;
    count = 0;
    ch = ast->nodes[node_index].first_child;
    while (ch >= 0) {
        ++count;
        ch = ast->nodes[ch].next_sibling;
    }
    return count;
}

static void diag_stmt_name(SlDslDiagList *diags, int level, int line, int col, const char *a, const char *name, const char *c)
{
    char msg[SLDSL_TEXT_SIZE];
    sldsl_msg3(msg, SLDSL_TEXT_SIZE, a, name, c);
    sldsl_diag_add(diags, level, line, col, msg);
}

static int clause_is_pos_key(const char *key)
{
    if (key == 0) return 0;
    return sldsl_n_eq(key, "pos_", 4);
}

static int prefixed_property_known_for_spec(const SlDslStmtSpec *spec, const char *key)
{
    static const char *prefixes[] = {
        "idle_",
        "hover_",
        "insensitive_",
        "selected_",
        "selected_idle_",
        "selected_hover_",
        "selected_insensitive_",
        "activate_",
        "replaced_",
        "show_",
        "hide_",
        0
    };
    int i;
    int len;
    const char *base;
    if (spec == 0 || key == 0) return 0;
    for (i = 0; prefixes[i] != 0; ++i) {
        len = sldsl_len(prefixes[i]);
        if (sldsl_n_eq(key, prefixes[i], len)) {
            base = key + len;
            if (base[0] != '\0' && sldsl_spec_has_property(spec, base)) return 1;
        }
    }
    return 0;
}

static int clause_known_for_spec(const SlDslStmtSpec *spec, const char *key)
{
    if (key == 0) return 1;
    if (sldsl_eq(key, "tail")) return 1;
    if (clause_is_pos_key(key)) return 1;
    if (sldsl_spec_has_property(spec, key)) return 1;
    if (prefixed_property_known_for_spec(spec, key)) return 1;
    if (sldsl_spec_has_positional(spec, key)) return 1;
    return 0;
}


static int text_is_simple_name(const char *text)
{
    int i;
    char tmp[SLDSL_TEXT_SIZE];
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, text, sldsl_len(text));
    if (tmp[0] == '\0') return 0;
    if (!sldsl_ch_name_start((unsigned char)tmp[0])) return 0;
    for (i = 1; tmp[i] != '\0'; ++i) {
        if (!sldsl_ch_name((unsigned char)tmp[i])) return 0;
    }
    return 1;
}

static int text_is_number_literal(const char *text)
{
    int i;
    int digits;
    int dots;
    char tmp[SLDSL_TEXT_SIZE];
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, text, sldsl_len(text));
    if (tmp[0] == '\0') return 0;
    i = 0;
    if (tmp[i] == '-') ++i;
    digits = 0;
    dots = 0;
    for (; tmp[i] != '\0'; ++i) {
        if (tmp[i] >= '0' && tmp[i] <= '9') { ++digits; continue; }
        if (tmp[i] == '.' && dots == 0) { ++dots; continue; }
        return 0;
    }
    return digits > 0;
}

static int text_is_quoted_literal(const char *text)
{
    int len;
    char tmp[SLDSL_TEXT_SIZE];
    char q;
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, text, sldsl_len(text));
    len = sldsl_len(tmp);
    if (len < 2) return 0;
    q = tmp[0];
    if (!(q == '\'' || q == '"')) return 0;
    return tmp[len - 1] == q;
}

static int text_is_simple_value(const char *text)
{
    char tmp[SLDSL_TEXT_SIZE];
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, text, sldsl_len(text));
    if (text_is_simple_name(tmp)) return 1;
    if (text_is_number_literal(tmp)) return 1;
    if (text_is_quoted_literal(tmp)) return 1;
    if (sldsl_eq(tmp, "True") || sldsl_eq(tmp, "False")) return 1;
    if (sldsl_eq(tmp, "true") || sldsl_eq(tmp, "false")) return 1;
    if (sldsl_eq(tmp, "None") || sldsl_eq(tmp, "none")) return 1;
    return 0;
}

static int text_has_not_prefix(const char *text, char *rest, int rest_size)
{
    char tmp[SLDSL_TEXT_SIZE];
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, text, sldsl_len(text));
    if (!sldsl_n_eq(tmp, "not", 3)) return 0;
    if (tmp[3] != '\0' && !sldsl_ch_space((unsigned char)tmp[3])) return 0;
    sldsl_trim_copy(rest, rest_size, tmp + 3, sldsl_len(tmp + 3));
    return 1;
}

static int find_simple_condition_op(const char *text, int *out_pos, int *out_len)
{
    int i;
    int quote;
    int esc;
    char c;
    if (out_pos != 0) *out_pos = -1;
    if (out_len != 0) *out_len = 0;
    if (text == 0) return 0;
    quote = 0;
    esc = 0;
    for (i = 0; text[i] != '\0'; ++i) {
        c = text[i];
        if (quote) {
            if (esc) { esc = 0; continue; }
            if (c == '\\') { esc = 1; continue; }
            if (c == quote) quote = 0;
            continue;
        }
        if (c == '\'' || c == '"') { quote = c; continue; }
        if (c == '(' || c == ')' || c == '[' || c == ']' || c == '{' || c == '}') return -1;
        if (c == '.' || c == '+' || c == '*' || c == '/' || c == '%' || c == '&' || c == '|') return -1;
        if ((c == '=' && text[i + 1] == '=') || (c == '!' && text[i + 1] == '=') || (c == '<' && text[i + 1] == '=') || (c == '>' && text[i + 1] == '=')) {
            if (out_pos != 0) *out_pos = i;
            if (out_len != 0) *out_len = 2;
            return 1;
        }
        if (c == '<' || c == '>') {
            if (out_pos != 0) *out_pos = i;
            if (out_len != 0) *out_len = 1;
            return 1;
        }
        if (c == '=') return -1;
    }
    return 0;
}

int sldsl_condition_is_simple(const char *expr)
{
    char tmp[SLDSL_TEXT_SIZE];
    char left[SLDSL_TEXT_SIZE];
    char right[SLDSL_TEXT_SIZE];
    char rest[SLDSL_TEXT_SIZE];
    int op_pos;
    int op_len;
    int op_rc;
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, expr, sldsl_len(expr));
    if (tmp[0] == '\0') return 0;
    if (text_has_not_prefix(tmp, rest, SLDSL_TEXT_SIZE)) return text_is_simple_name(rest);
    op_pos = -1;
    op_len = 0;
    op_rc = find_simple_condition_op(tmp, &op_pos, &op_len);
    if (op_rc < 0) return 0;
    if (op_rc == 0) return text_is_simple_value(tmp);
    sldsl_trim_copy(left, SLDSL_TEXT_SIZE, tmp, op_pos);
    sldsl_trim_copy(right, SLDSL_TEXT_SIZE, tmp + op_pos + op_len, sldsl_len(tmp + op_pos + op_len));
    if (!text_is_simple_name(left)) return 0;
    if (!text_is_simple_value(right)) return 0;
    return 1;
}

static int action_name_is_portable(const char *name)
{
    if (sldsl_eq(name, "Start")) return 1;
    if (sldsl_eq(name, "Return")) return 1;
    if (sldsl_eq(name, "Jump")) return 1;
    if (sldsl_eq(name, "Call")) return 1;
    if (sldsl_eq(name, "Show")) return 1;
    if (sldsl_eq(name, "Hide")) return 1;
    if (sldsl_eq(name, "ShowMenu")) return 1;
    if (sldsl_eq(name, "ShowTransient")) return 1;
    if (sldsl_eq(name, "ToggleScreen")) return 1;
    if (sldsl_eq(name, "MainMenu")) return 1;
    if (sldsl_eq(name, "Quit")) return 1;
    if (sldsl_eq(name, "NullAction")) return 1;
    if (sldsl_eq(name, "SetScreenVariable")) return 1;
    if (sldsl_eq(name, "SetScreenVar")) return 1;
    if (sldsl_eq(name, "SetVariable")) return 1;
    if (sldsl_eq(name, "ToggleScreenVariable")) return 1;
    if (sldsl_eq(name, "ToggleVariable")) return 1;
    if (sldsl_eq(name, "IncrementScreenVariable")) return 1;
    if (sldsl_eq(name, "IncrementVariable")) return 1;
    return 0;
}

static int simple_action_arg_is_portable(const char *arg)
{
    char tmp[SLDSL_TEXT_SIZE];
    char left[SLDSL_TEXT_SIZE];
    char right[SLDSL_TEXT_SIZE];
    int eq;
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, arg, sldsl_len(arg));
    if (tmp[0] == '\0') return 1;
    eq = sldsl_find_char_top(tmp, '=');
    if (eq >= 0) {
        sldsl_trim_copy(left, SLDSL_TEXT_SIZE, tmp, eq);
        sldsl_trim_copy(right, SLDSL_TEXT_SIZE, tmp + eq + 1, sldsl_len(tmp + eq + 1));
        if (!text_is_simple_name(left)) return 0;
        return text_is_simple_value(right);
    }
    return text_is_simple_value(tmp);
}

static int action_args_are_portable(const char *args)
{
    int i;
    int start;
    int depth;
    int quote;
    int esc;
    int saw_nonempty;
    char part[SLDSL_TEXT_SIZE];
    char c;
    if (args == 0) return 1;
    i = 0;
    start = 0;
    depth = 0;
    quote = 0;
    esc = 0;
    saw_nonempty = 0;
    while (1) {
        c = args[i];
        if (quote) {
            if (esc) esc = 0;
            else if (c == '\\') esc = 1;
            else if (c == quote) quote = 0;
        } else {
            if (c == '\'' || c == '"') quote = c;
            else if (c == '(' || c == '[' || c == '{') ++depth;
            else if (c == ')' || c == ']' || c == '}') {
                if (depth <= 0) return 0;
                --depth;
            } else if ((c == ',' && depth == 0) || c == '\0') {
                sldsl_trim_copy(part, SLDSL_TEXT_SIZE, args + start, i - start);
                if (part[0] != '\0') {
                    if (!simple_action_arg_is_portable(part)) return 0;
                    saw_nonempty = 1;
                }
                start = i + 1;
            }
        }
        if (c == '\0') break;
        ++i;
    }
    return depth == 0 && quote == 0 && (saw_nonempty || args[0] == '\0');
}

static int portable_action_single(const char *expr)
{
    int i;
    int j;
    int rp;
    char tmp[SLDSL_TEXT_SIZE];
    char name[SLDSL_NAME_SIZE];
    char args[SLDSL_TEXT_SIZE];
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, expr, sldsl_len(expr));
    if (tmp[0] == '\0') return 0;
    if (!sldsl_ch_name_start((unsigned char)tmp[0])) return 0;
    i = 0;
    while (sldsl_ch_name((unsigned char)tmp[i])) ++i;
    sldsl_copy_len(name, SLDSL_NAME_SIZE, tmp, i);
    if (!action_name_is_portable(name)) return 0;
    j = i;
    while (tmp[j] != '\0' && sldsl_ch_space((unsigned char)tmp[j])) ++j;
    if (tmp[j] == '\0') return 1;
    if (tmp[j] != '(') return 0;
    rp = sldsl_find_matching_rparen(tmp, j);
    if (rp < j) return 0;
    if (tmp[rp + 1] != '\0') return 0;
    sldsl_copy_len(args, SLDSL_TEXT_SIZE, tmp + j + 1, rp - j - 1);
    return action_args_are_portable(args);
}

static int portable_action_list_inner(const char *inner)
{
    int i;
    int start;
    int depth;
    int quote;
    int esc;
    int any;
    char part[SLDSL_TEXT_SIZE];
    char c;
    if (inner == 0) return 0;
    i = 0;
    start = 0;
    depth = 0;
    quote = 0;
    esc = 0;
    any = 0;
    while (1) {
        c = inner[i];
        if (quote) {
            if (esc) esc = 0;
            else if (c == '\\') esc = 1;
            else if (c == quote) quote = 0;
        } else {
            if (c == '\'' || c == '"') quote = c;
            else if (c == '(' || c == '[' || c == '{') ++depth;
            else if (c == ')' || c == ']' || c == '}') { if (depth > 0) --depth; }
            else if ((c == ',' && depth == 0) || c == '\0') {
                sldsl_trim_copy(part, SLDSL_TEXT_SIZE, inner + start, i - start);
                if (part[0] != '\0') {
                    if (!sldsl_action_is_portable(part)) return 0;
                    any = 1;
                }
                start = i + 1;
            }
        }
        if (c == '\0') break;
        ++i;
    }
    return any;
}

int sldsl_action_is_portable(const char *expr)
{
    char tmp[SLDSL_TEXT_SIZE];
    char inner[SLDSL_TEXT_SIZE];
    int len;
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, expr, sldsl_len(expr));
    len = sldsl_len(tmp);
    if (len <= 0) return 0;
    if (tmp[0] == '[' && tmp[len - 1] == ']') {
        sldsl_copy_len(inner, SLDSL_TEXT_SIZE, tmp + 1, len - 2);
        return portable_action_list_inner(inner);
    }
    return portable_action_single(tmp);
}

static void validate_strict_action_clause(const SlDslClause *cl, SlDslDiagList *diags)
{
    char msg[SLDSL_TEXT_SIZE];
    if (cl == 0 || !sldsl_is_action_property(cl->key)) return;
    if (sldsl_action_is_portable(cl->value)) return;
    sldsl_msg3(msg, SLDSL_TEXT_SIZE, "non-portable or Python-dependent action '", cl->value, "'");
    sldsl_diag_add(diags, SLDSL_DIAG_ERROR, cl->line, cl->column, msg);
}

static void validate_simple_condition_node(const SlDslNode *n, SlDslDiagList *diags)
{
    char msg[SLDSL_TEXT_SIZE];
    if (n == 0) return;
    if (!(n->kind == SLDSL_NODE_IF || n->kind == SLDSL_NODE_ELIF || n->kind == SLDSL_NODE_SHOWIF)) return;
    if (sldsl_condition_is_simple(n->tail)) return;
    sldsl_msg3(msg, SLDSL_TEXT_SIZE, "condition is outside ScreenLang RenPy Subset v0.5: '", n->tail, "'");
    sldsl_diag_add(diags, SLDSL_DIAG_ERROR, n->line, n->column, msg);
}

static void validate_statement(const SlDslRegistry *r, const SlDslAst *ast, int node_index, const SlDslParseOptions *options, SlDslDiagList *diags)
{
    const SlDslNode *n;
    const SlDslStmtSpec *spec;
    int child_count;
    int a;
    int b;
    int ci;
    int cj;
    const SlDslClause *ca;
    const SlDslClause *cb;
    if (r == 0 || ast == 0 || node_index < 0 || node_index >= ast->node_count) return;
    n = &ast->nodes[node_index];
    spec = sldsl_find_spec(r, n->head);
    if (spec == 0) return;
    if (options == 0 || options->strict_children_mode) {
        child_count = count_children(ast, node_index);
        if (spec->children_mode == SLDSL_CHILDREN_NONE && child_count > 0) {
            diag_stmt_name(diags, SLDSL_DIAG_ERROR, n->line, n->column, "statement '", n->head, "' does not accept children");
        }
        if (spec->children_mode == SLDSL_CHILDREN_ONE && child_count > 1) {
            diag_stmt_name(diags, SLDSL_DIAG_ERROR, n->line, n->column, "statement '", n->head, "' accepts only one child");
        }
    }
    if (options != 0 && options->strict_unknown_property) {
        ci = n->first_clause;
        while (ci >= 0) {
            ca = &ast->clauses[ci];
            if (!clause_known_for_spec(spec, ca->key)) {
                diag_stmt_name(diags, SLDSL_DIAG_ERROR, ca->line, ca->column, "unknown property '", ca->key, "'");
            }
            ci = ca->next_clause;
        }
    }
    if (options != 0 && options->strict_repeated_property) {
        a = 0;
        ci = n->first_clause;
        while (ci >= 0) {
            ca = &ast->clauses[ci];
            if (!clause_is_pos_key(ca->key) && !sldsl_eq(ca->key, "tail") && !sldsl_spec_has_positional(spec, ca->key)) {
                b = a + 1;
                cj = ca->next_clause;
                while (cj >= 0) {
                    cb = &ast->clauses[cj];
                    if (sldsl_eq(ca->key, cb->key)) {
                        diag_stmt_name(diags, SLDSL_DIAG_ERROR, cb->line, cb->column, "screen statement property repeated: '", ca->key, "'");
                    }
                    cj = cb->next_clause;
                    ++b;
                }
            }
            ci = ca->next_clause;
            ++a;
        }
    }
}

int sldsl_validate_ast(const SlDslRegistry *r, const SlDslAst *ast, const SlDslParseOptions *options, SlDslDiagList *diags)
{
    int i;
    int p;
    int ci;
    const SlDslClause *cl;
    const SlDslStmtSpec *spec;
    if (r == 0 || ast == 0) return SLDSL_ERR;
    for (i = 1; i < ast->node_count; ++i) {
        if (ast->nodes[i].kind == SLDSL_NODE_STMT) validate_statement(r, ast, i, options, diags);
        if (options != 0 && options->strict_no_python) {
            if (ast->nodes[i].kind == SLDSL_NODE_PYTHON) {
                sldsl_diag_add(diags, SLDSL_DIAG_ERROR, ast->nodes[i].line, ast->nodes[i].column, "python statements are disabled in ScreenLang RenPy Subset v0.5");
            }
            if (ast->nodes[i].kind == SLDSL_NODE_RAW && sldsl_eq(ast->nodes[i].head, "$")) {
                sldsl_diag_add(diags, SLDSL_DIAG_ERROR, ast->nodes[i].line, ast->nodes[i].column, "inline python is disabled in ScreenLang RenPy Subset v0.5");
            }
        }
        if (options != 0 && options->strict_simple_conditions) validate_simple_condition_node(&ast->nodes[i], diags);
        if (options != 0 && options->strict_portable_actions) {
            ci = ast->nodes[i].first_clause;
            while (ci >= 0) {
                cl = &ast->clauses[ci];
                validate_strict_action_clause(cl, diags);
                ci = cl->next_clause;
            }
        }
        if (ast->nodes[i].kind == SLDSL_NODE_HAS) {
            p = ast->nodes[i].parent;
            spec = 0;
            if (p >= 0) spec = sldsl_find_spec(r, ast->nodes[p].head);
            if (p < 0 || spec == 0 || spec->children_mode == SLDSL_CHILDREN_NONE) {
                sldsl_diag_add(diags, SLDSL_DIAG_ERROR, ast->nodes[i].line, ast->nodes[i].column, "has is only valid inside a container statement");
            }
            if (!(sldsl_eq(ast->nodes[i].tail, "fixed") || sldsl_eq(ast->nodes[i].tail, "grid") || sldsl_eq(ast->nodes[i].tail, "hbox") || sldsl_eq(ast->nodes[i].tail, "side") || sldsl_eq(ast->nodes[i].tail, "vbox"))) {
                sldsl_diag_add(diags, SLDSL_DIAG_ERROR, ast->nodes[i].line, ast->nodes[i].column, "has must target fixed/grid/hbox/side/vbox");
            }
        }
    }
    return diags != 0 && diags->error_count ? SLDSL_ERR_PARSE : SLDSL_OK;
}
