#include "atln/atln_params.h"

static ATLN_Bool atln_param_is_space(char c)
{
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
        return ATLN_TRUE;
    }
    return ATLN_FALSE;
}

static ATLN_Span atln_param_trim(ATLN_Span s)
{
    while (s.len > 0 && atln_param_is_space(s.ptr[0])) {
        s.ptr = s.ptr + 1;
        s.len = s.len - 1;
    }
    while (s.len > 0 && atln_param_is_space(s.ptr[s.len - 1])) {
        s.len = s.len - 1;
    }
    return s;
}

static int atln_param_find_top(ATLN_Span s, char ch)
{
    int i;
    int depth;
    char c;
    i = 0;
    depth = 0;
    while (i < s.len) {
        c = s.ptr[i];
        if (c == '(' || c == '[' || c == '{') {
            depth = depth + 1;
        } else if (c == ')' || c == ']' || c == '}') {
            if (depth > 0) depth = depth - 1;
        } else if (c == ch && depth == 0) {
            return i;
        }
        i = i + 1;
    }
    return -1;
}

static ATLN_Value atln_param_value_from_span(ATLN_Span s)
{
    ATLN_Fixed n;
    s = atln_param_trim(s);
    if (s.len == 0) {
        return atln_value_none();
    }
    if (atln_span_eq_cstr(s, "True")) {
        return atln_value_bool(ATLN_TRUE, s, 0, 0);
    }
    if (atln_span_eq_cstr(s, "False")) {
        return atln_value_bool(ATLN_FALSE, s, 0, 0);
    }
    if (atln_span_eq_cstr(s, "None")) {
        return atln_value_none();
    }
    if (atln_fixed_parse(s, &n) == ATLN_OK) {
        return atln_value_fixed(n, s, 0, 0);
    }
    return atln_value_expr(s, 0, 0);
}

ATLN_Result atln_param_sig_init(ATLN_ParamSig *sig, ATLN_Arena *arena, int capacity)
{
    if (sig == 0 || arena == 0 || capacity < 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    sig->items = 0;
    sig->count = 0;
    sig->capacity = capacity;
    sig->required_count = 0;
    sig->child_index = -1;
    sig->old_index = -1;
    sig->new_index = -1;
    if (capacity > 0) {
        sig->items = (ATLN_Param *) atln_arena_alloc_zero(arena, sizeof(ATLN_Param) * (size_t) capacity, sizeof(void *));
        if (sig->items == 0) {
            return ATLN_ERR_OOM;
        }
    }
    return ATLN_OK;
}

ATLN_Result atln_param_sig_add(ATLN_ParamSig *sig, ATLN_Span name, ATLN_ParamKind kind, ATLN_Bool has_initial, ATLN_Value initial)
{
    ATLN_Param *p;
    if (sig == 0 || sig->count >= sig->capacity || name.len <= 0) {
        return ATLN_ERR_OVERFLOW;
    }
    p = &sig->items[sig->count];
    p->name = name;
    p->kind = kind;
    p->has_initial = has_initial;
    p->initial = initial;
    if (has_initial == ATLN_FALSE && kind != ATLN_PARAM_ARGS && kind != ATLN_PARAM_KWARGS) {
        sig->required_count = sig->required_count + 1;
    }
    if (atln_span_eq_cstr(name, "child")) {
        sig->child_index = sig->count;
    } else if (atln_span_eq_cstr(name, "old_widget")) {
        sig->old_index = sig->count;
    } else if (atln_span_eq_cstr(name, "new_widget")) {
        sig->new_index = sig->count;
    }
    sig->count = sig->count + 1;
    return ATLN_OK;
}

ATLN_Result atln_param_sig_parse(ATLN_ParamSig *sig, ATLN_Span text)
{
    int start;
    int i;
    int depth;
    ATLN_ParamKind mode;
    ATLN_Span part;
    ATLN_Span name;
    ATLN_Span init;
    ATLN_Value value;
    int eq;
    char c;
    ATLN_Result r;
    if (sig == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    start = 0;
    i = 0;
    depth = 0;
    mode = ATLN_PARAM_POS_OR_KEY;
    while (i <= text.len) {
        c = (i < text.len) ? text.ptr[i] : ',';
        if (i < text.len) {
            if (c == '(' || c == '[' || c == '{') {
                depth = depth + 1;
            } else if (c == ')' || c == ']' || c == '}') {
                if (depth > 0) depth = depth - 1;
            }
        }
        if ((i == text.len || c == ',') && depth == 0) {
            part.ptr = text.ptr + start;
            part.len = i - start;
            part = atln_param_trim(part);
            if (part.len > 0) {
                if (atln_span_eq_cstr(part, "*")) {
                    mode = ATLN_PARAM_KEY_ONLY;
                } else {
                    if (part.len >= 2 && part.ptr[0] == '*' && part.ptr[1] == '*') {
                        name.ptr = part.ptr + 2;
                        name.len = part.len - 2;
                        name = atln_param_trim(name);
                        r = atln_param_sig_add(sig, name, ATLN_PARAM_KWARGS, ATLN_FALSE, atln_value_none());
                    } else if (part.len >= 1 && part.ptr[0] == '*') {
                        name.ptr = part.ptr + 1;
                        name.len = part.len - 1;
                        name = atln_param_trim(name);
                        r = atln_param_sig_add(sig, name, ATLN_PARAM_ARGS, ATLN_FALSE, atln_value_none());
                        mode = ATLN_PARAM_KEY_ONLY;
                    } else {
                        eq = atln_param_find_top(part, '=');
                        if (eq >= 0) {
                            name.ptr = part.ptr;
                            name.len = eq;
                            init.ptr = part.ptr + eq + 1;
                            init.len = part.len - eq - 1;
                            name = atln_param_trim(name);
                            value = atln_param_value_from_span(init);
                            r = atln_param_sig_add(sig, name, mode, ATLN_TRUE, value);
                        } else {
                            name = atln_param_trim(part);
                            r = atln_param_sig_add(sig, name, mode, ATLN_FALSE, atln_value_none());
                        }
                    }
                    if (r != ATLN_OK) {
                        return r;
                    }
                }
            }
            start = i + 1;
        }
        i = i + 1;
    }
    return ATLN_OK;
}

int atln_param_sig_find(const ATLN_ParamSig *sig, ATLN_Span name)
{
    int i;
    if (sig == 0) {
        return -1;
    }
    i = 0;
    while (i < sig->count) {
        if (atln_span_eq(sig->items[i].name, name)) {
            return i;
        }
        i = i + 1;
    }
    return -1;
}

ATLN_Result atln_curry_init(ATLN_Curry *curry, ATLN_Arena *arena, const ATLN_ParamSig *sig)
{
    int i;
    if (curry == 0 || arena == 0 || sig == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    curry->sig = sig;
    curry->binding_count = sig->count;
    curry->bindings = 0;
    if (sig->count > 0) {
        curry->bindings = (ATLN_ParamBinding *) atln_arena_alloc_zero(arena, sizeof(ATLN_ParamBinding) * (size_t) sig->count, sizeof(void *));
        if (curry->bindings == 0) {
            return ATLN_ERR_OOM;
        }
    }
    i = 0;
    while (i < sig->count) {
        if (sig->items[i].has_initial) {
            curry->bindings[i].is_set = ATLN_TRUE;
            curry->bindings[i].value = sig->items[i].initial;
        }
        i = i + 1;
    }
    return ATLN_OK;
}

ATLN_Result atln_curry_bind_pos(ATLN_Curry *curry, ATLN_Value value, int *io_pos)
{
    int i;
    if (curry == 0 || io_pos == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    i = *io_pos;
    while (i < curry->binding_count && curry->sig->items[i].kind == ATLN_PARAM_KEY_ONLY) {
        i = i + 1;
    }
    if (i >= curry->binding_count || curry->sig->items[i].kind == ATLN_PARAM_KWARGS) {
        return ATLN_ERR_OVERFLOW;
    }
    curry->bindings[i].is_set = ATLN_TRUE;
    curry->bindings[i].value = value;
    *io_pos = i + 1;
    return ATLN_OK;
}

ATLN_Result atln_curry_bind_key(ATLN_Curry *curry, ATLN_Span name, ATLN_Value value)
{
    int index;
    if (curry == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    index = atln_param_sig_find(curry->sig, name);
    if (index < 0 || index >= curry->binding_count) {
        return ATLN_ERR_NOT_FOUND;
    }
    curry->bindings[index].is_set = ATLN_TRUE;
    curry->bindings[index].value = value;
    return ATLN_OK;
}

ATLN_Result atln_curry_get(const ATLN_Curry *curry, int index, ATLN_Value *out_value)
{
    if (curry == 0 || out_value == 0 || index < 0 || index >= curry->binding_count) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (curry->bindings[index].is_set == ATLN_FALSE) {
        return ATLN_ERR_NOT_FOUND;
    }
    *out_value = curry->bindings[index].value;
    return ATLN_OK;
}

ATLN_Bool atln_param_sig_is_complete(const ATLN_ParamSig *sig, const ATLN_Curry *curry)
{
    int i;
    if (sig == 0 || curry == 0) {
        return ATLN_FALSE;
    }
    i = 0;
    while (i < sig->count) {
        if (sig->items[i].has_initial == ATLN_FALSE && sig->items[i].kind != ATLN_PARAM_ARGS && sig->items[i].kind != ATLN_PARAM_KWARGS) {
            if (i >= curry->binding_count || curry->bindings[i].is_set == ATLN_FALSE) {
                return ATLN_FALSE;
            }
        }
        i = i + 1;
    }
    return ATLN_TRUE;
}
