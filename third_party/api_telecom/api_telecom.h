/* api_telecom.h - API Telecom (C89)
   A small, agnostic command registry + reflection + dispatch bridge.
   - No IO, no parsing, no knowledge of external libraries.
   - You provide: storage, wrappers/binds, and an input system (DSL/console/etc).
*/

#ifndef API_TELECOM_H
#define API_TELECOM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h> /* size_t */

/* ---------------------- Types ---------------------- */

typedef enum api_tc_type {
    API_TC_VOID = 0,
    API_TC_I32,
    API_TC_F32,
    API_TC_STR,
    API_TC_PTR,
    API_TC_ANY /* wildcard: skip type-check for this param */
} api_tc_type;

typedef struct api_tc_value {
    api_tc_type type;
    union {
        long        i32;   /* C89 portable integer bucket */
        float       f32;
        const char *str;   /* non-owning */
        void       *ptr;   /* non-owning */
    } as;
} api_tc_value;

typedef struct api_tc_param {
    const char *name;
    api_tc_type type;
} api_tc_param;

struct api_tc_ctx;

/* Generic callable signature:
   - args is an array of api_tc_value (length argc)
   - out_ret is optional for void return; required for non-void if you want the value
   - user_data is an opaque closure pointer set at bind time
*/
typedef int (*api_tc_callable)(
    struct api_tc_ctx *ctx,
    const api_tc_value *args,
    int argc,
    api_tc_value *out_ret,
    void *user_data
);

typedef struct api_tc_entry {
    const char         *name;        /* command name, e.g. "load_sf2" */
    const char         *doc;         /* optional doc/help string (non-owning) */

    api_tc_type         ret_type;

    const api_tc_param *params;      /* non-owning pointer to array */
    int                 param_count;

    api_tc_callable      call;       /* wrapper (agnostic) */
    void                *user_data;  /* closure for wrapper */
} api_tc_entry;

/* ---------------------- Errors ---------------------- */

typedef enum api_tc_err {
    API_TC_OK = 0,

    API_TC_ERR_NOT_FOUND  = -1,
    API_TC_ERR_BAD_ARITY  = -2,
    API_TC_ERR_BAD_TYPE   = -3,
    API_TC_ERR_TABLE_FULL = -4,
    API_TC_ERR_DUPLICATE  = -5,
    API_TC_ERR_NULL       = -6,
    API_TC_ERR_BAD_RET    = -7
} api_tc_err;

const char *api_tc_errstr(int code);

/* ---------------------- Hooks ---------------------- */

typedef void (*api_tc_pre_hook)(
    struct api_tc_ctx *ctx,
    const api_tc_entry *entry,
    const api_tc_value *args,
    int argc,
    void *hook_user
);

typedef void (*api_tc_post_hook)(
    struct api_tc_ctx *ctx,
    const api_tc_entry *entry,
    const api_tc_value *args,
    int argc,
    int call_rc,
    const api_tc_value *ret_or_null,
    void *hook_user
);

/* ---------------------- Context ---------------------- */

typedef struct api_tc_ctx {
    api_tc_entry *table;     /* user-provided storage */
    int capacity;
    int count;

    api_tc_pre_hook  pre;
    api_tc_post_hook post;
    void *hook_user;

    /* Agnostic user pointer (optional) */
    void *user;
} api_tc_ctx;

/* ---------------------- Lifecycle ---------------------- */

int  api_tc_init(api_tc_ctx *ctx, api_tc_entry *storage, int capacity);
void api_tc_set_hooks(api_tc_ctx *ctx, api_tc_pre_hook pre, api_tc_post_hook post, void *hook_user);

void api_tc_set_user(api_tc_ctx *ctx, void *user);
void *api_tc_get_user(api_tc_ctx *ctx);

/* ---------------------- Registry ---------------------- */

int api_tc_register(api_tc_ctx *ctx, const api_tc_entry *entry);
const api_tc_entry *api_tc_find(const api_tc_ctx *ctx, const char *name);

/* Reflection: iterate commands */
int api_tc_count(const api_tc_ctx *ctx);
const api_tc_entry *api_tc_at(const api_tc_ctx *ctx, int index);

/* ---------------------- Invocation ---------------------- */

int api_tc_validate_call(const api_tc_entry *e, const api_tc_value *args, int argc);

int api_tc_invoke(
    api_tc_ctx *ctx,
    const char *name,
    const api_tc_value *args,
    int argc,
    api_tc_value *out_ret
);

/* ---------------------- Value constructors ---------------------- */

api_tc_value api_tc_v_void(void);
api_tc_value api_tc_v_i32(long v);
api_tc_value api_tc_v_f32(float v);
api_tc_value api_tc_v_str(const char *v);
api_tc_value api_tc_v_ptr(void *v);

/* ---------------------- Convenience macros ---------------------- */

#define API_TC_PARAM(_name, _type) { (_name), (_type) }
#define API_TC_UNUSED(x) (void)(x)

#ifdef __cplusplus
}
#endif

#endif /* API_TELECOM_H */
