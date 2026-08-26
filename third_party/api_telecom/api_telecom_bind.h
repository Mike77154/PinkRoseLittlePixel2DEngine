/* api_telecom_bind.h - Helper macros for binding wrappers to API Telecom (C89)
   Goal: reduce boilerplate when exposing C APIs as string-dispatched commands.

   Pattern:
     1) Use API_TC_DEF_* macro at FILE SCOPE to generate:
        - a wrapper function (api_tc_callable)
        - a static param array
        - a static template entry: <sym>_tpl

     2) In your module init:
        - optionally copy template, set user_data, then register.

   Telecom stays agnostic: these helpers know nothing about DSL/IO/libs.
*/

#ifndef API_TELECOM_BIND_H
#define API_TELECOM_BIND_H

#include "api_telecom.h"

/* ---------- Internal: safe argument access (still validates in core) ---------- */

#define API_TC__REQ_ARGC(_n) \
    do { if (argc != (_n)) return API_TC_ERR_BAD_ARITY; } while (0)

#define API_TC__REQ_TYPE(_i, _t) \
    do { if (args[(_i)].type != (_t)) return API_TC_ERR_BAD_TYPE; } while (0)

/* ---------- VOID returns ---------- */

#define API_TC_DEF_VOID0(sym, cmd_name, doc_str, real_fn) \
    static int sym##_call(api_tc_ctx *ctx, const api_tc_value *args, int argc, api_tc_value *out_ret, void *ud) { \
        API_TC_UNUSED(ctx); API_TC_UNUSED(args); API_TC_UNUSED(out_ret); API_TC_UNUSED(ud); \
        API_TC__REQ_ARGC(0); \
        real_fn(); \
        return API_TC_OK; \
    } \
    static const api_tc_entry sym##_tpl = { \
        (cmd_name), (doc_str), API_TC_VOID, (const api_tc_param*)0, 0, sym##_call, (void*)0 \
    }

#define API_TC_DEF_VOID_STR(sym, cmd_name, doc_str, p0_name, real_fn) \
    static const api_tc_param sym##_params[] = { API_TC_PARAM((p0_name), API_TC_STR) }; \
    static int sym##_call(api_tc_ctx *ctx, const api_tc_value *args, int argc, api_tc_value *out_ret, void *ud) { \
        API_TC_UNUSED(ctx); API_TC_UNUSED(out_ret); API_TC_UNUSED(ud); \
        API_TC__REQ_ARGC(1); API_TC__REQ_TYPE(0, API_TC_STR); \
        real_fn(args[0].as.str); \
        return API_TC_OK; \
    } \
    static const api_tc_entry sym##_tpl = { \
        (cmd_name), (doc_str), API_TC_VOID, sym##_params, 1, sym##_call, (void*)0 \
    }

#define API_TC_DEF_VOID_I32(sym, cmd_name, doc_str, p0_name, real_fn) \
    static const api_tc_param sym##_params[] = { API_TC_PARAM((p0_name), API_TC_I32) }; \
    static int sym##_call(api_tc_ctx *ctx, const api_tc_value *args, int argc, api_tc_value *out_ret, void *ud) { \
        API_TC_UNUSED(ctx); API_TC_UNUSED(out_ret); API_TC_UNUSED(ud); \
        API_TC__REQ_ARGC(1); API_TC__REQ_TYPE(0, API_TC_I32); \
        real_fn(args[0].as.i32); \
        return API_TC_OK; \
    } \
    static const api_tc_entry sym##_tpl = { \
        (cmd_name), (doc_str), API_TC_VOID, sym##_params, 1, sym##_call, (void*)0 \
    }

#define API_TC_DEF_VOID_F32(sym, cmd_name, doc_str, p0_name, real_fn) \
    static const api_tc_param sym##_params[] = { API_TC_PARAM((p0_name), API_TC_F32) }; \
    static int sym##_call(api_tc_ctx *ctx, const api_tc_value *args, int argc, api_tc_value *out_ret, void *ud) { \
        API_TC_UNUSED(ctx); API_TC_UNUSED(out_ret); API_TC_UNUSED(ud); \
        API_TC__REQ_ARGC(1); API_TC__REQ_TYPE(0, API_TC_F32); \
        real_fn(args[0].as.f32); \
        return API_TC_OK; \
    } \
    static const api_tc_entry sym##_tpl = { \
        (cmd_name), (doc_str), API_TC_VOID, sym##_params, 1, sym##_call, (void*)0 \
    }

#define API_TC_DEF_VOID_PTR(sym, cmd_name, doc_str, p0_name, real_fn) \
    static const api_tc_param sym##_params[] = { API_TC_PARAM((p0_name), API_TC_PTR) }; \
    static int sym##_call(api_tc_ctx *ctx, const api_tc_value *args, int argc, api_tc_value *out_ret, void *ud) { \
        API_TC_UNUSED(ctx); API_TC_UNUSED(out_ret); API_TC_UNUSED(ud); \
        API_TC__REQ_ARGC(1); API_TC__REQ_TYPE(0, API_TC_PTR); \
        real_fn(args[0].as.ptr); \
        return API_TC_OK; \
    } \
    static const api_tc_entry sym##_tpl = { \
        (cmd_name), (doc_str), API_TC_VOID, sym##_params, 1, sym##_call, (void*)0 \
    }

#define API_TC_DEF_VOID_STR_STR(sym, cmd_name, doc_str, p0_name, p1_name, real_fn) \
    static const api_tc_param sym##_params[] = { \
        API_TC_PARAM((p0_name), API_TC_STR), \
        API_TC_PARAM((p1_name), API_TC_STR) \
    }; \
    static int sym##_call(api_tc_ctx *ctx, const api_tc_value *args, int argc, api_tc_value *out_ret, void *ud) { \
        API_TC_UNUSED(ctx); API_TC_UNUSED(out_ret); API_TC_UNUSED(ud); \
        API_TC__REQ_ARGC(2); API_TC__REQ_TYPE(0, API_TC_STR); API_TC__REQ_TYPE(1, API_TC_STR); \
        real_fn(args[0].as.str, args[1].as.str); \
        return API_TC_OK; \
    } \
    static const api_tc_entry sym##_tpl = { \
        (cmd_name), (doc_str), API_TC_VOID, sym##_params, 2, sym##_call, (void*)0 \
    }

/* ---------- VOID returns, with user_data injected as first argument ---------- */

#define API_TC_DEF_VOID_UD_STR(sym, cmd_name, doc_str, p0_name, real_fn) \
    static const api_tc_param sym##_params[] = { API_TC_PARAM((p0_name), API_TC_STR) }; \
    static int sym##_call(api_tc_ctx *ctx, const api_tc_value *args, int argc, api_tc_value *out_ret, void *ud) { \
        API_TC_UNUSED(ctx); API_TC_UNUSED(out_ret); \
        API_TC__REQ_ARGC(1); API_TC__REQ_TYPE(0, API_TC_STR); \
        real_fn(ud, args[0].as.str); \
        return API_TC_OK; \
    } \
    static const api_tc_entry sym##_tpl = { \
        (cmd_name), (doc_str), API_TC_VOID, sym##_params, 1, sym##_call, (void*)0 \
    }

#define API_TC_DEF_VOID_UD_STR_STR(sym, cmd_name, doc_str, p0_name, p1_name, real_fn) \
    static const api_tc_param sym##_params[] = { \
        API_TC_PARAM((p0_name), API_TC_STR), \
        API_TC_PARAM((p1_name), API_TC_STR) \
    }; \
    static int sym##_call(api_tc_ctx *ctx, const api_tc_value *args, int argc, api_tc_value *out_ret, void *ud) { \
        API_TC_UNUSED(ctx); API_TC_UNUSED(out_ret); \
        API_TC__REQ_ARGC(2); API_TC__REQ_TYPE(0, API_TC_STR); API_TC__REQ_TYPE(1, API_TC_STR); \
        real_fn(ud, args[0].as.str, args[1].as.str); \
        return API_TC_OK; \
    } \
    static const api_tc_entry sym##_tpl = { \
        (cmd_name), (doc_str), API_TC_VOID, sym##_params, 2, sym##_call, (void*)0 \
    }

/* ---------- I32 returns ---------- */

#define API_TC_DEF_I32_0(sym, cmd_name, doc_str, real_fn) \
    static int sym##_call(api_tc_ctx *ctx, const api_tc_value *args, int argc, api_tc_value *out_ret, void *ud) { \
        long r; \
        API_TC_UNUSED(ctx); API_TC_UNUSED(args); API_TC_UNUSED(ud); \
        API_TC__REQ_ARGC(0); \
        if (!out_ret) return API_TC_ERR_BAD_RET; \
        r = (long)real_fn(); \
        *out_ret = api_tc_v_i32(r); \
        return API_TC_OK; \
    } \
    static const api_tc_entry sym##_tpl = { \
        (cmd_name), (doc_str), API_TC_I32, (const api_tc_param*)0, 0, sym##_call, (void*)0 \
    }

#define API_TC_DEF_I32_STR(sym, cmd_name, doc_str, p0_name, real_fn) \
    static const api_tc_param sym##_params[] = { API_TC_PARAM((p0_name), API_TC_STR) }; \
    static int sym##_call(api_tc_ctx *ctx, const api_tc_value *args, int argc, api_tc_value *out_ret, void *ud) { \
        long r; \
        API_TC_UNUSED(ctx); API_TC_UNUSED(ud); \
        API_TC__REQ_ARGC(1); API_TC__REQ_TYPE(0, API_TC_STR); \
        if (!out_ret) return API_TC_ERR_BAD_RET; \
        r = (long)real_fn(args[0].as.str); \
        *out_ret = api_tc_v_i32(r); \
        return API_TC_OK; \
    } \
    static const api_tc_entry sym##_tpl = { \
        (cmd_name), (doc_str), API_TC_I32, sym##_params, 1, sym##_call, (void*)0 \
    }

#define API_TC_DEF_I32_I32I32(sym, cmd_name, doc_str, p0_name, p1_name, real_fn) \
    static const api_tc_param sym##_params[] = { \
        API_TC_PARAM((p0_name), API_TC_I32), \
        API_TC_PARAM((p1_name), API_TC_I32) \
    }; \
    static int sym##_call(api_tc_ctx *ctx, const api_tc_value *args, int argc, api_tc_value *out_ret, void *ud) { \
        long r; \
        API_TC_UNUSED(ctx); API_TC_UNUSED(ud); \
        API_TC__REQ_ARGC(2); API_TC__REQ_TYPE(0, API_TC_I32); API_TC__REQ_TYPE(1, API_TC_I32); \
        if (!out_ret) return API_TC_ERR_BAD_RET; \
        r = (long)real_fn(args[0].as.i32, args[1].as.i32); \
        *out_ret = api_tc_v_i32(r); \
        return API_TC_OK; \
    } \
    static const api_tc_entry sym##_tpl = { \
        (cmd_name), (doc_str), API_TC_I32, sym##_params, 2, sym##_call, (void*)0 \
    }

/* ---------- Registration helper ----------
   Copies the template entry, optionally sets user_data, registers it. */
static int api_tc_register_tpl(api_tc_ctx *ctx, const api_tc_entry *tpl, void *user_data) {
    api_tc_entry e;
    if (!ctx || !tpl) return API_TC_ERR_NULL;
    e = *tpl;
    e.user_data = user_data;
    return api_tc_register(ctx, &e);
}

#endif /* API_TELECOM_BIND_H */
