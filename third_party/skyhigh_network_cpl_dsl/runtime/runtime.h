#ifndef CPL_RUNTIME_H
#define CPL_RUNTIME_H

#include <stdio.h>

#include "symtab.h"
#include "value.h"

#define CPL_RT_MAX_PROFILES 8
#define CPL_RT_MAX_MODULES 32
#define CPL_RT_MAX_FIELDS 64
#define CPL_RT_MAX_PATCHES 128
#define CPL_RT_MAX_RULES 128

typedef struct RtField {
    int key_sym;
    CplValue default_value;
    CplValue current_value;
} RtField;

typedef struct RtModule {
    int name_sym;
    int preset_sym;
    RtField fields[CPL_RT_MAX_FIELDS];
    int field_count;
} RtModule;

typedef struct RtPatch {
    int state_sym;
    int module_sym;
    int key_sym;
    CplValue value;
} RtPatch;

typedef struct RtRule {
    int cond_sym;
    int action_sym;
} RtRule;

typedef struct RtProfile {
    int name_sym;
    int host_sym;
    int target_sym;
    int current_state_sym;

    RtModule modules[CPL_RT_MAX_MODULES];
    int module_count;

    RtPatch patches[CPL_RT_MAX_PATCHES];
    int patch_count;

    RtRule rules[CPL_RT_MAX_RULES];
    int rule_count;

    int loading_module_index;
    int loading_state_sym;
    int loading_patch_module_sym;
} RtProfile;

typedef struct Runtime {
    Symtab *symtab;
    RtProfile profiles[CPL_RT_MAX_PROFILES];
    int profile_count;
    int current_profile_index;
} Runtime;

void runtime_init(Runtime *runtime, Symtab *symtab);
int runtime_begin_profile(Runtime *runtime, int name_sym, int host_sym, char *error, size_t error_cap);
int runtime_set_target(Runtime *runtime, int target_sym, char *error, size_t error_cap);
int runtime_begin_module(Runtime *runtime, int module_sym, int preset_sym, char *error, size_t error_cap);
int runtime_set_default_field(Runtime *runtime, int key_sym, int value_sym, char *error, size_t error_cap);
int runtime_end_module(Runtime *runtime, char *error, size_t error_cap);
int runtime_begin_state(Runtime *runtime, int state_sym, char *error, size_t error_cap);
int runtime_begin_patch(Runtime *runtime, int module_sym, char *error, size_t error_cap);
int runtime_set_patch_field(Runtime *runtime, int key_sym, int value_sym, char *error, size_t error_cap);
int runtime_end_patch(Runtime *runtime, char *error, size_t error_cap);
int runtime_end_state(Runtime *runtime, char *error, size_t error_cap);
int runtime_add_rule(Runtime *runtime, int cond_sym, int action_sym, char *error, size_t error_cap);
int runtime_end_profile(Runtime *runtime, char *error, size_t error_cap);

int runtime_find_profile(const Runtime *runtime, int name_sym);
int runtime_dispatch_event(Runtime *runtime, int profile_index, int event_sym, char *error, size_t error_cap);
void runtime_dump(const Runtime *runtime, FILE *out);

#endif
