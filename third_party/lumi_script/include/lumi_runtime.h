#ifndef LUMI_RUNTIME_H
#define LUMI_RUNTIME_H

#include "lumi_registry.h"
#include "lumi_store.h"
#include "lumi_vm.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef lumi_store_entry lumi_rt_var;

typedef struct lumi_runtime {
    lumi_log_fn       log;
    void*             log_user;
    lumi_sleep_fn     sleep;
    void*             sleep_user;
    lumi_registry     registry;
    lumi_store        store;
    const lumi_program* program;
    lumi_slice        entry_name;
    lumi_slice        current_block;
    lumi_value        return_value;
    lumi_u8           has_return;
    int               last_error;
    lumi_vm           vm;
} lumi_runtime;

void lumi_rt_init(lumi_runtime* rt, lumi_log_fn log, void* log_user);
void lumi_rt_reset_state(lumi_runtime* rt);
void lumi_rt_set_sleep(lumi_runtime* rt, lumi_sleep_fn sleep_fn, void* sleep_user);
int  lumi_rt_bind(lumi_runtime* rt, const char* name, lumi_u16 name_len, lumi_cmd_fn fn, void* user);
int  lumi_rt_bind_ex(lumi_runtime* rt, lumi_slice name, lumi_u16 min_args, lumi_u16 max_args, lumi_cmd_fn fn, void* user, lumi_u16 flags);
void lumi_rt_mount(lumi_runtime* rt, const lumi_program* program);
int  lumi_rt_run(lumi_runtime* rt, lumi_slice entry_name);
int  lumi_rt_run_cstr(lumi_runtime* rt, const char* entry_name);
int  lumi_rt_emit_event(lumi_runtime* rt, lumi_slice event_name);
int  lumi_rt_exec_stmt(lumi_runtime* rt, lumi_id stmt);
int  lumi_rt_call_command_node(lumi_runtime* rt, lumi_id stmt);
int  lumi_rt_set_var(lumi_runtime* rt, lumi_slice name, lumi_value value);
int  lumi_rt_get_var(const lumi_runtime* rt, lumi_slice name, lumi_value* out_value);
lumi_bool lumi_rt_eval_condition(const lumi_runtime* rt, lumi_slice cond);
void lumi_rt_log(lumi_runtime* rt, int level, const char* msg);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_RUNTIME_H */
