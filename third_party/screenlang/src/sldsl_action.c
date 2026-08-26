#include "sldsl_internal.h"

static void action_unquote_copy(char *dst, int dst_size, const char *src)
{
    char tmp[SLDSL_TEXT_SIZE];
    int len;
    char q;
    if (dst == 0 || dst_size <= 0) return;
    dst[0] = '\0';
    if (src == 0) return;
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, src, sldsl_len(src));
    len = sldsl_len(tmp);
    if (len >= 2) {
        q = tmp[0];
        if ((q == '\'' || q == '"') && tmp[len - 1] == q) {
            sldsl_copy_len(dst, dst_size, tmp + 1, len - 2);
            return;
        }
    }
    sldsl_copy(dst, dst_size, tmp);
}

static int text_to_int_default(const char *text, int fallback)
{
    char tmp[SLDSL_TEXT_SIZE];
    int i;
    int sign;
    int v;
    if (text == 0) return fallback;
    action_unquote_copy(tmp, SLDSL_TEXT_SIZE, text);
    if (tmp[0] == '\0') return fallback;
    i = 0;
    sign = 1;
    if (tmp[i] == '-') { sign = -1; ++i; }
    v = 0;
    if (tmp[i] == '\0') return fallback;
    while (tmp[i] != '\0') {
        if (tmp[i] < '0' || tmp[i] > '9') return fallback;
        v = v * 10 + (tmp[i] - '0');
        ++i;
    }
    return v * sign;
}

void sldsl_screen_vars_init(SlDslScreenVars *vars)
{
    if (vars == 0) return;
    sldsl_zero(vars, (int)sizeof(*vars));
}

int sldsl_screen_vars_find(const SlDslScreenVars *vars, const char *name)
{
    int i;
    if (vars == 0 || name == 0 || name[0] == '\0') return -1;
    for (i = 0; i < vars->var_count; ++i) {
        if (vars->vars[i].is_set && sldsl_eq(vars->vars[i].name, name)) return i;
    }
    return -1;
}

const char *sldsl_screen_vars_get(const SlDslScreenVars *vars, const char *name, const char *fallback)
{
    int idx;
    idx = sldsl_screen_vars_find(vars, name);
    if (idx < 0) return fallback;
    return vars->vars[idx].value;
}

int sldsl_screen_vars_set(SlDslScreenVars *vars, const char *name, const char *value)
{
    int idx;
    if (vars == 0 || name == 0 || name[0] == '\0') return SLDSL_ERR;
    idx = sldsl_screen_vars_find(vars, name);
    if (idx < 0) {
        if (vars->var_count >= SLDSL_MAX_SCREEN_VARS) return SLDSL_ERR_CAPACITY;
        idx = vars->var_count;
        ++vars->var_count;
        sldsl_zero(&vars->vars[idx], (int)sizeof(vars->vars[idx]));
        sldsl_copy(vars->vars[idx].name, SLDSL_NAME_SIZE, name);
        vars->vars[idx].is_set = 1;
    }
    sldsl_copy(vars->vars[idx].value, SLDSL_TEXT_SIZE, value != 0 ? value : "");
    return SLDSL_OK;
}

int sldsl_screen_vars_apply_default(SlDslScreenVars *vars, const char *name, const char *value)
{
    if (vars == 0 || name == 0 || name[0] == '\0') return SLDSL_ERR;
    if (sldsl_screen_vars_find(vars, name) >= 0) return SLDSL_OK;
    return sldsl_screen_vars_set(vars, name, value != 0 ? value : "");
}

void sldsl_action_clear(SlDslAction *action)
{
    if (action == 0) return;
    sldsl_zero(action, (int)sizeof(*action));
}

static int action_add_arg(SlDslAction *action, const char *part)
{
    char tmp[SLDSL_TEXT_SIZE];
    char key[SLDSL_NAME_SIZE];
    char value[SLDSL_TEXT_SIZE];
    int eq;
    int idx;
    if (action == 0 || part == 0) return SLDSL_ERR;
    if (action->arg_count >= SLDSL_MAX_ACTION_ARGS) return SLDSL_ERR_CAPACITY;
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, part, sldsl_len(part));
    if (tmp[0] == '\0') return SLDSL_OK;
    key[0] = '\0';
    value[0] = '\0';
    eq = sldsl_find_char_top(tmp, '=');
    if (eq >= 0) {
        sldsl_trim_copy(key, SLDSL_NAME_SIZE, tmp, eq);
        sldsl_trim_copy(value, SLDSL_TEXT_SIZE, tmp + eq + 1, sldsl_len(tmp + eq + 1));
    } else {
        sldsl_copy(value, SLDSL_TEXT_SIZE, tmp);
    }
    idx = action->arg_count;
    ++action->arg_count;
    sldsl_copy(action->arg_keys[idx], SLDSL_NAME_SIZE, key);
    sldsl_copy(action->arg_values[idx], SLDSL_TEXT_SIZE, value);
    return SLDSL_OK;
}

static int action_parse_args(const char *args, SlDslAction *action)
{
    int i;
    int start;
    int depth;
    int quote;
    int esc;
    char c;
    char part[SLDSL_TEXT_SIZE];
    int rc;
    if (args == 0 || args[0] == '\0') return SLDSL_OK;
    i = 0;
    start = 0;
    depth = 0;
    quote = 0;
    esc = 0;
    while (1) {
        c = args[i];
        if (quote) {
            if (esc) esc = 0;
            else if (c == '\\') esc = 1;
            else if (c == quote) quote = 0;
        } else {
            if (c == '\'' || c == '"') quote = c;
            else if (c == '(' || c == '[' || c == '{') ++depth;
            else if (c == ')' || c == ']' || c == '}') { if (depth > 0) --depth; }
            else if ((c == ',' && depth == 0) || c == '\0') {
                sldsl_trim_copy(part, SLDSL_TEXT_SIZE, args + start, i - start);
                rc = action_add_arg(action, part);
                if (rc < 0) return rc;
                start = i + 1;
            }
        }
        if (c == '\0') break;
        ++i;
    }
    return quote == 0 && depth == 0 ? SLDSL_OK : SLDSL_ERR_PARSE;
}

int sldsl_action_parse(const char *expr, SlDslAction *action)
{
    char tmp[SLDSL_TEXT_SIZE];
    char args[SLDSL_TEXT_SIZE];
    int i;
    int j;
    int rp;
    if (action == 0) return SLDSL_ERR;
    sldsl_action_clear(action);
    if (expr == 0) return SLDSL_ERR;
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, expr, sldsl_len(expr));
    if (tmp[0] == '\0') return SLDSL_ERR_PARSE;
    if (!sldsl_ch_name_start((unsigned char)tmp[0])) return SLDSL_ERR_PARSE;
    i = 0;
    while (sldsl_ch_name((unsigned char)tmp[i])) ++i;
    sldsl_copy_len(action->name, SLDSL_NAME_SIZE, tmp, i);
    j = i;
    while (tmp[j] != '\0' && sldsl_ch_space((unsigned char)tmp[j])) ++j;
    if (tmp[j] == '\0') return SLDSL_OK;
    if (tmp[j] != '(') return SLDSL_ERR_PARSE;
    rp = sldsl_find_matching_rparen(tmp, j);
    if (rp < j) return SLDSL_ERR_PARSE;
    if (tmp[rp + 1] != '\0') return SLDSL_ERR_PARSE;
    sldsl_copy_len(args, SLDSL_TEXT_SIZE, tmp + j + 1, rp - j - 1);
    sldsl_copy(action->args, SLDSL_TEXT_SIZE, args);
    return action_parse_args(args, action);
}

static int dispatch_builtin_screen_var(SlDslActionDispatch *dispatch, const SlDslAction *action)
{
    char name[SLDSL_NAME_SIZE];
    char value[SLDSL_TEXT_SIZE];
    const char *old_value;
    int n;
    int delta;
    if (dispatch == 0 || action == 0 || dispatch->screen_vars == 0 || !dispatch->update_screen_vars) return SLDSL_OK;
    if (sldsl_eq(action->name, "SetScreenVariable") || sldsl_eq(action->name, "SetScreenVar") || sldsl_eq(action->name, "SetVariable")) {
        if (action->arg_count < 2) return SLDSL_ERR_PARSE;
        action_unquote_copy(name, SLDSL_NAME_SIZE, action->arg_values[0]);
        action_unquote_copy(value, SLDSL_TEXT_SIZE, action->arg_values[1]);
        return sldsl_screen_vars_set(dispatch->screen_vars, name, value);
    }
    if (sldsl_eq(action->name, "ToggleScreenVariable") || sldsl_eq(action->name, "ToggleVariable")) {
        if (action->arg_count < 1) return SLDSL_ERR_PARSE;
        action_unquote_copy(name, SLDSL_NAME_SIZE, action->arg_values[0]);
        old_value = sldsl_screen_vars_get(dispatch->screen_vars, name, "0");
        if (sldsl_eq(old_value, "0") || sldsl_eq(old_value, "False") || sldsl_eq(old_value, "false")) return sldsl_screen_vars_set(dispatch->screen_vars, name, "1");
        return sldsl_screen_vars_set(dispatch->screen_vars, name, "0");
    }
    if (sldsl_eq(action->name, "IncrementScreenVariable") || sldsl_eq(action->name, "IncrementVariable")) {
        if (action->arg_count < 1) return SLDSL_ERR_PARSE;
        action_unquote_copy(name, SLDSL_NAME_SIZE, action->arg_values[0]);
        delta = 1;
        if (action->arg_count >= 2) delta = text_to_int_default(action->arg_values[1], 1);
        old_value = sldsl_screen_vars_get(dispatch->screen_vars, name, "0");
        n = text_to_int_default(old_value, 0) + delta;
        value[0] = '\0';
        if (n < 0) {
            sldsl_copy(value, SLDSL_TEXT_SIZE, "-");
            n = -n;
        }
        {
            char digits[32];
            char rev[32];
            char tmp_value[SLDSL_TEXT_SIZE];
            int i;
            int j;
            if (n == 0) {
                sldsl_copy(tmp_value, SLDSL_TEXT_SIZE, value);
                sldsl_join2(value, SLDSL_TEXT_SIZE, tmp_value, "0");
            } else {
                i = 0;
                while (n > 0 && i < 31) {
                    rev[i] = (char)('0' + (n % 10));
                    n /= 10;
                    ++i;
                }
                j = 0;
                while (i > 0 && j < 31) {
                    --i;
                    digits[j] = rev[i];
                    ++j;
                }
                digits[j] = '\0';
                sldsl_copy(tmp_value, SLDSL_TEXT_SIZE, value);
                sldsl_join2(value, SLDSL_TEXT_SIZE, tmp_value, digits);
            }
        }
        return sldsl_screen_vars_set(dispatch->screen_vars, name, value);
    }
    return SLDSL_OK;
}

static int dispatch_one_expr(SlDslActionDispatch *dispatch, const SlDslAst *ast, int node_index, const char *owner, const char *expr)
{
    SlDslAction action;
    int rc;
    rc = sldsl_action_parse(expr, &action);
    if (rc != SLDSL_OK) return rc;
    rc = dispatch_builtin_screen_var(dispatch, &action);
    if (rc != SLDSL_OK) return rc;
    if (dispatch != 0 && dispatch->dispatch != 0) return dispatch->dispatch(dispatch->user, &action, ast, node_index, owner, expr);
    return SLDSL_OK;
}

static int dispatch_action_list(SlDslActionDispatch *dispatch, const SlDslAst *ast, int node_index, const char *owner, const char *inner)
{
    int i;
    int start;
    int depth;
    int quote;
    int esc;
    char c;
    char part[SLDSL_TEXT_SIZE];
    int rc;
    i = 0;
    start = 0;
    depth = 0;
    quote = 0;
    esc = 0;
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
                    rc = sldsl_action_dispatch_expr(dispatch, ast, node_index, owner, part);
                    if (rc != SLDSL_OK) return rc;
                }
                start = i + 1;
            }
        }
        if (c == '\0') break;
        ++i;
    }
    return quote == 0 && depth == 0 ? SLDSL_OK : SLDSL_ERR_PARSE;
}

int sldsl_action_dispatch_expr(SlDslActionDispatch *dispatch, const SlDslAst *ast, int node_index, const char *owner, const char *expr)
{
    char tmp[SLDSL_TEXT_SIZE];
    char inner[SLDSL_TEXT_SIZE];
    int len;
    if (expr == 0) return SLDSL_ERR;
    sldsl_trim_copy(tmp, SLDSL_TEXT_SIZE, expr, sldsl_len(expr));
    len = sldsl_len(tmp);
    if (len >= 2 && tmp[0] == '[' && tmp[len - 1] == ']') {
        sldsl_copy_len(inner, SLDSL_TEXT_SIZE, tmp + 1, len - 2);
        return dispatch_action_list(dispatch, ast, node_index, owner, inner);
    }
    return dispatch_one_expr(dispatch, ast, node_index, owner, tmp);
}
