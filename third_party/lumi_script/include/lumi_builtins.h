#ifndef LUMI_BUILTINS_H
#define LUMI_BUILTINS_H

#include "lumi_runtime.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_builtin_options {
    lumi_u8 button_immediate;
    lumi_u8 log_show;
    lumi_u8 bind_ui_aliases;
    lumi_u8 bind_vm_primitives;
} lumi_builtin_options;

typedef struct lumi_builtin_state {
    lumi_builtin_options opt;
} lumi_builtin_state;

void lumi_builtin_options_default(lumi_builtin_options* opt);
lumi_slice lumi_builtin_trim_slice(lumi_slice s);
lumi_bool lumi_builtin_value_equal(lumi_value a, lumi_value b);
lumi_value lumi_builtin_eval_atom(const lumi_runtime* rt, lumi_slice s);
lumi_bool lumi_builtin_eval_condition(const lumi_runtime* rt, lumi_slice cond);

int  lumi_builtin_noop(void* user, lumi_runtime* rt, const lumi_slice* argv, lumi_u16 argc, lumi_id action_stmt);
int  lumi_builtin_show(void* user, lumi_runtime* rt, const lumi_slice* argv, lumi_u16 argc, lumi_id action_stmt);
int  lumi_builtin_button(void* user, lumi_runtime* rt, const lumi_slice* argv, lumi_u16 argc, lumi_id action_stmt);
int  lumi_builtin_emit(void* user, lumi_runtime* rt, const lumi_slice* argv, lumi_u16 argc, lumi_id action_stmt);
int  lumi_builtin_set(void* user, lumi_runtime* rt, const lumi_slice* argv, lumi_u16 argc, lumi_id action_stmt);
int  lumi_builtin_get(void* user, lumi_runtime* rt, const lumi_slice* argv, lumi_u16 argc, lumi_id action_stmt);

int  lumi_builtins_install(lumi_runtime* rt, const lumi_builtin_options* opt);
int  lumi_builtins_install_ui(lumi_runtime* rt, lumi_builtin_state* state);
int  lumi_builtins_install_vm(lumi_runtime* rt, lumi_builtin_state* state);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_BUILTINS_H */
