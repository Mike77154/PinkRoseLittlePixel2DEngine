#include "lumi_builtins.h"
#include "lumi_util.h"

static lumi_builtin_state g_builtin_state;

void lumi_builtin_options_default(lumi_builtin_options* opt)
{
    if (opt == 0) return;
    opt->button_immediate = 1u;
    opt->log_show = 1u;
    opt->bind_ui_aliases = 1u;
    opt->bind_vm_primitives = 1u;
}

lumi_slice lumi_builtin_trim_slice(lumi_slice s)
{
    return lumi_slice_trim(s);
}

lumi_bool lumi_builtin_value_equal(lumi_value a, lumi_value b)
{
    if (a.type == LUMI_TYPE_SYMBOL) a.type = (lumi_u8)LUMI_TYPE_STRING;
    if (b.type == LUMI_TYPE_SYMBOL) b.type = (lumi_u8)LUMI_TYPE_STRING;
    if (a.type != b.type) return LUMI_FALSE;
    switch (a.type) {
        case LUMI_TYPE_BOOL: return (a.as.b == b.as.b) ? LUMI_TRUE : LUMI_FALSE;
        case LUMI_TYPE_I32: return (a.as.i32 == b.as.i32) ? LUMI_TRUE : LUMI_FALSE;
        case LUMI_TYPE_U32: return (a.as.u32 == b.as.u32) ? LUMI_TRUE : LUMI_FALSE;
        case LUMI_TYPE_FIXED: return (a.as.fixed == b.as.fixed) ? LUMI_TRUE : LUMI_FALSE;
        case LUMI_TYPE_STRING: return lumi_slice_eq(a.as.str, b.as.str);
        case LUMI_TYPE_NULL: return LUMI_TRUE;
        default: return LUMI_FALSE;
    }
}

lumi_value lumi_builtin_eval_atom(const lumi_runtime* rt, lumi_slice s)
{
    lumi_value v;
    s = lumi_builtin_trim_slice(s);
    if (rt != 0 && lumi_rt_get_var(rt, s, &v) == LUMI_OK) return v;
    lumi_value_from_slice(s, &v);
    return v;
}

lumi_bool lumi_builtin_eval_condition(const lumi_runtime* rt, lumi_slice cond)
{
    lumi_slice s;
    lumi_u16 pos;
    lumi_slice left;
    lumi_slice right;
    lumi_value a;
    lumi_value b;
    s = lumi_builtin_trim_slice(cond);
    if (lumi_slice_is_empty(s)) return LUMI_FALSE;
    if (lumi_slice_eq_cstr(s, "true")) return LUMI_TRUE;
    if (lumi_slice_eq_cstr(s, "false")) return LUMI_FALSE;
    if (lumi_slice_eq_cstr(s, "1")) return LUMI_TRUE;
    if (lumi_slice_eq_cstr(s, "0")) return LUMI_FALSE;
    if (lumi_slice_starts_with_cstr(s, "not ")) {
        lumi_slice inner;
        inner.ptr = s.ptr + 4;
        inner.len = (lumi_u16)(s.len - 4u);
        return lumi_builtin_eval_condition(rt, inner) ? LUMI_FALSE : LUMI_TRUE;
    }
    if (lumi_slice_find_cstr(s, "==", &pos) == LUMI_OK) {
        left = lumi_slice_from_parts(s.ptr, pos);
        right = lumi_slice_from_parts(s.ptr + pos + 2, (lumi_u16)(s.len - pos - 2u));
        a = lumi_builtin_eval_atom(rt, left);
        b = lumi_builtin_eval_atom(rt, right);
        return lumi_builtin_value_equal(a, b);
    }
    if (lumi_slice_find_cstr(s, "!=", &pos) == LUMI_OK) {
        left = lumi_slice_from_parts(s.ptr, pos);
        right = lumi_slice_from_parts(s.ptr + pos + 2, (lumi_u16)(s.len - pos - 2u));
        a = lumi_builtin_eval_atom(rt, left);
        b = lumi_builtin_eval_atom(rt, right);
        return lumi_builtin_value_equal(a, b) ? LUMI_FALSE : LUMI_TRUE;
    }
    a = lumi_builtin_eval_atom(rt, s);
    return lumi_value_truthy(a);
}

int lumi_builtin_noop(void* user, lumi_runtime* rt, const lumi_slice* argv, lumi_u16 argc, lumi_id action_stmt)
{
    LUMI_UNUSED(user);
    LUMI_UNUSED(rt);
    LUMI_UNUSED(argv);
    LUMI_UNUSED(argc);
    LUMI_UNUSED(action_stmt);
    return LUMI_OK;
}

int lumi_builtin_show(void* user, lumi_runtime* rt, const lumi_slice* argv, lumi_u16 argc, lumi_id action_stmt)
{
    lumi_u16 i;
    lumi_builtin_state* state;
    LUMI_UNUSED(action_stmt);
    state = (lumi_builtin_state*)user;
    if (state != 0 && state->opt.log_show && rt != 0 && rt->log != 0) {
        for (i = 0u; i < argc; i = (lumi_u16)(i + 1u)) {
            rt->log(rt->log_user, LUMI_LOG_INFO, argv[i].ptr, (lumi_u32)argv[i].len);
            if (i + 1u < argc) rt->log(rt->log_user, LUMI_LOG_INFO, " ", 1u);
        }
        rt->log(rt->log_user, LUMI_LOG_INFO, "\n", 1u);
    }
    return LUMI_OK;
}

int lumi_builtin_button(void* user, lumi_runtime* rt, const lumi_slice* argv, lumi_u16 argc, lumi_id action_stmt)
{
    lumi_builtin_state* state;
    LUMI_UNUSED(argv);
    LUMI_UNUSED(argc);
    state = (lumi_builtin_state*)user;
    if (state != 0 && state->opt.button_immediate && action_stmt != LUMI_ID_NONE) {
        return lumi_rt_exec_stmt(rt, action_stmt);
    }
    return LUMI_OK;
}

int lumi_builtin_emit(void* user, lumi_runtime* rt, const lumi_slice* argv, lumi_u16 argc, lumi_id action_stmt)
{
    LUMI_UNUSED(user);
    LUMI_UNUSED(action_stmt);
    if (rt == 0 || argv == 0 || argc == 0u) return LUMI_ERR_BAD_ARG;
    return lumi_rt_emit_event(rt, argv[0]);
}

int lumi_builtin_set(void* user, lumi_runtime* rt, const lumi_slice* argv, lumi_u16 argc, lumi_id action_stmt)
{
    lumi_value v;
    LUMI_UNUSED(user);
    LUMI_UNUSED(action_stmt);
    if (rt == 0 || argv == 0 || argc < 2u) return LUMI_ERR_BAD_ARG;
    lumi_value_from_slice(argv[1], &v);
    return lumi_rt_set_var(rt, argv[0], v);
}

int lumi_builtin_get(void* user, lumi_runtime* rt, const lumi_slice* argv, lumi_u16 argc, lumi_id action_stmt)
{
    lumi_value v;
    char out[64];
    LUMI_UNUSED(user);
    LUMI_UNUSED(action_stmt);
    if (rt == 0 || argv == 0 || argc == 0u) return LUMI_ERR_BAD_ARG;
    if (lumi_rt_get_var(rt, argv[0], &v) != LUMI_OK) return LUMI_ERR_NOT_FOUND;
    if (rt->log != 0) {
        lumi_value_to_cstr(v, out, (lumi_u16)sizeof(out));
        rt->log(rt->log_user, LUMI_LOG_INFO, out, lumi_cstr_len32(out));
        rt->log(rt->log_user, LUMI_LOG_INFO, "\n", 1u);
    }
    return LUMI_OK;
}

static int bind_name(lumi_runtime* rt, const char* name, lumi_cmd_fn fn, lumi_builtin_state* state)
{
    return lumi_rt_bind(rt, name, lumi_cstr_len(name), fn, (void*)state);
}

int lumi_builtins_install_ui(lumi_runtime* rt, lumi_builtin_state* state)
{
    int rc;
    if (rt == 0 || state == 0) return LUMI_ERR_BAD_ARG;
    rc = bind_name(rt, "show", lumi_builtin_show, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "text", lumi_builtin_show, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "label", lumi_builtin_show, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "button", lumi_builtin_button, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "input", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "image", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "panel", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "row", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "column", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "grid", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "choice", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "sound", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "music", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "transition", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "progress", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "bar", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "menu", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "slider", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "checkbox", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "speed", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "behavior", lumi_builtin_noop, state); if (rc != LUMI_OK) return rc;
    return LUMI_OK;
}

int lumi_builtins_install_vm(lumi_runtime* rt, lumi_builtin_state* state)
{
    int rc;
    if (rt == 0 || state == 0) return LUMI_ERR_BAD_ARG;
    rc = bind_name(rt, "emit_ui", lumi_builtin_emit, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "vm.set", lumi_builtin_set, state); if (rc != LUMI_OK) return rc;
    rc = bind_name(rt, "vm.get", lumi_builtin_get, state); if (rc != LUMI_OK) return rc;
    return LUMI_OK;
}

int lumi_builtins_install(lumi_runtime* rt, const lumi_builtin_options* opt)
{
    lumi_builtin_options local_opt;
    int rc;
    if (rt == 0) return LUMI_ERR_BAD_ARG;
    if (opt == 0) {
        lumi_builtin_options_default(&local_opt);
        g_builtin_state.opt = local_opt;
    } else {
        g_builtin_state.opt = *opt;
    }
    if (g_builtin_state.opt.bind_ui_aliases) {
        rc = lumi_builtins_install_ui(rt, &g_builtin_state);
        if (rc != LUMI_OK) return rc;
    }
    if (g_builtin_state.opt.bind_vm_primitives) {
        rc = lumi_builtins_install_vm(rt, &g_builtin_state);
        if (rc != LUMI_OK) return rc;
    }
    return LUMI_OK;
}
