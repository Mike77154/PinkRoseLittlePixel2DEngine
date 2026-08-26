/* api_telecom.c - API Telecom (C89) */

#include "api_telecom.h"
#include <string.h> /* strcmp */

const char *api_tc_errstr(int code) {
    switch (code) {
    case API_TC_OK: return "ok";
    case API_TC_ERR_NOT_FOUND: return "not found";
    case API_TC_ERR_BAD_ARITY: return "bad arity";
    case API_TC_ERR_BAD_TYPE: return "bad type";
    case API_TC_ERR_TABLE_FULL: return "table full";
    case API_TC_ERR_DUPLICATE: return "duplicate";
    case API_TC_ERR_NULL: return "null";
    case API_TC_ERR_BAD_RET: return "bad return";
    default: return "unknown";
    }
}

int api_tc_init(api_tc_ctx *ctx, api_tc_entry *storage, int capacity) {
    if (!ctx || !storage || capacity <= 0) return API_TC_ERR_NULL;

    ctx->table = storage;
    ctx->capacity = capacity;
    ctx->count = 0;

    ctx->pre = (api_tc_pre_hook)0;
    ctx->post = (api_tc_post_hook)0;
    ctx->hook_user = (void*)0;

    ctx->user = (void*)0;
    return API_TC_OK;
}

void api_tc_set_hooks(api_tc_ctx *ctx, api_tc_pre_hook pre, api_tc_post_hook post, void *hook_user) {
    if (!ctx) return;
    ctx->pre = pre;
    ctx->post = post;
    ctx->hook_user = hook_user;
}

void api_tc_set_user(api_tc_ctx *ctx, void *user) {
    if (!ctx) return;
    ctx->user = user;
}

void *api_tc_get_user(api_tc_ctx *ctx) {
    if (!ctx) return (void*)0;
    return ctx->user;
}

static int api_tc_name_exists(const api_tc_ctx *ctx, const char *name) {
    int i;
    if (!ctx || !name) return 0;
    for (i = 0; i < ctx->count; i++) {
        if (ctx->table[i].name && strcmp(ctx->table[i].name, name) == 0) return 1;
    }
    return 0;
}

int api_tc_register(api_tc_ctx *ctx, const api_tc_entry *entry) {
    api_tc_entry *dst;
    if (!ctx || !entry) return API_TC_ERR_NULL;
    if (!entry->name || !entry->call) return API_TC_ERR_NULL;
    if (ctx->count >= ctx->capacity) return API_TC_ERR_TABLE_FULL;
    if (api_tc_name_exists(ctx, entry->name)) return API_TC_ERR_DUPLICATE;

    dst = &ctx->table[ctx->count++];
    *dst = *entry; /* shallow copy; pointers inside entry remain non-owning */
    return API_TC_OK;
}

const api_tc_entry *api_tc_find(const api_tc_ctx *ctx, const char *name) {
    int i;
    if (!ctx || !name) return (const api_tc_entry*)0;

    for (i = 0; i < ctx->count; i++) {
        if (ctx->table[i].name && strcmp(ctx->table[i].name, name) == 0) {
            return &ctx->table[i];
        }
    }
    return (const api_tc_entry*)0;
}

int api_tc_count(const api_tc_ctx *ctx) {
    if (!ctx) return 0;
    return ctx->count;
}

const api_tc_entry *api_tc_at(const api_tc_ctx *ctx, int index) {
    if (!ctx) return (const api_tc_entry*)0;
    if (index < 0 || index >= ctx->count) return (const api_tc_entry*)0;
    return &ctx->table[index];
}

int api_tc_validate_call(const api_tc_entry *e, const api_tc_value *args, int argc) {
    int i;
    if (!e) return API_TC_ERR_NULL;
    if (argc != e->param_count) return API_TC_ERR_BAD_ARITY;
    if (argc > 0 && !args) return API_TC_ERR_NULL;

    if (e->params) {
        for (i = 0; i < argc; i++) {
            if (e->params[i].type == API_TC_ANY) continue;
            if (args[i].type != e->params[i].type) return API_TC_ERR_BAD_TYPE;
        }
    }
    return API_TC_OK;
}

int api_tc_invoke(
    api_tc_ctx *ctx,
    const char *name,
    const api_tc_value *args,
    int argc,
    api_tc_value *out_ret
) {
    const api_tc_entry *e;
    int v;
    api_tc_value ret_local;

    if (!ctx || !name) return API_TC_ERR_NULL;

    e = api_tc_find(ctx, name);
    if (!e) return API_TC_ERR_NOT_FOUND;

    v = api_tc_validate_call(e, args, argc);
    if (v != API_TC_OK) return v;

    if (e->ret_type != API_TC_VOID && !out_ret) {
        /* You asked to invoke a non-void command but gave no out_ret target */
        return API_TC_ERR_BAD_RET;
    }

    if (ctx->pre) ctx->pre(ctx, e, args, argc, ctx->hook_user);

    if (e->ret_type == API_TC_VOID) {
        v = e->call(ctx, args, argc, (api_tc_value*)0, e->user_data);
        if (ctx->post) ctx->post(ctx, e, args, argc, v, (const api_tc_value*)0, ctx->hook_user);
        return v;
    }

    /* non-void: capture */
    ret_local = api_tc_v_void();
    v = e->call(ctx, args, argc, &ret_local, e->user_data);

    if (v == API_TC_OK) {
        *out_ret = ret_local;
    }

    if (ctx->post) ctx->post(ctx, e, args, argc, v, &ret_local, ctx->hook_user);

    return v;
}

/* ---------------------- Value constructors ---------------------- */

api_tc_value api_tc_v_void(void) {
    api_tc_value x;
    x.type = API_TC_VOID;
    x.as.ptr = (void*)0;
    return x;
}

api_tc_value api_tc_v_i32(long v) {
    api_tc_value x;
    x.type = API_TC_I32;
    x.as.i32 = v;
    return x;
}

api_tc_value api_tc_v_f32(float v) {
    api_tc_value x;
    x.type = API_TC_F32;
    x.as.f32 = v;
    return x;
}

api_tc_value api_tc_v_str(const char *v) {
    api_tc_value x;
    x.type = API_TC_STR;
    x.as.str = v;
    return x;
}

api_tc_value api_tc_v_ptr(void *v) {
    api_tc_value x;
    x.type = API_TC_PTR;
    x.as.ptr = v;
    return x;
}
