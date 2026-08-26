#include "runtime.h"

#include <stdio.h>
#include <string.h>

static void runtime_zero_profile(RtProfile *profile)
{
    memset(profile, 0, sizeof(*profile));
    profile->loading_module_index = -1;
}

void runtime_init(Runtime *runtime, Symtab *symtab)
{
    int i;
    runtime->symtab = symtab;
    runtime->profile_count = 0;
    runtime->current_profile_index = -1;
    for (i = 0; i < CPL_RT_MAX_PROFILES; ++i) {
        runtime_zero_profile(&runtime->profiles[i]);
    }
}

static RtProfile *runtime_current_profile(Runtime *runtime)
{
    if (runtime->current_profile_index < 0 || runtime->current_profile_index >= runtime->profile_count) {
        return (RtProfile *)0;
    }
    return &runtime->profiles[runtime->current_profile_index];
}

static RtModule *runtime_find_module_mut(RtProfile *profile, int module_sym)
{
    int i;
    for (i = 0; i < profile->module_count; ++i) {
        if (profile->modules[i].name_sym == module_sym) {
            return &profile->modules[i];
        }
    }
    return (RtModule *)0;
}

static RtField *runtime_find_field_mut(RtModule *module, int key_sym)
{
    int i;
    for (i = 0; i < module->field_count; ++i) {
        if (module->fields[i].key_sym == key_sym) {
            return &module->fields[i];
        }
    }
    return (RtField *)0;
}

static RtField *runtime_ensure_field(RtModule *module, int key_sym, char *error)
{
    RtField *field;

    field = runtime_find_field_mut(module, key_sym);
    if (field != (RtField *)0) {
        return field;
    }

    if (module->field_count >= CPL_RT_MAX_FIELDS) {
        sprintf(error, "module field capacity exceeded");
        return (RtField *)0;
    }

    field = &module->fields[module->field_count++];
    field->key_sym = key_sym;
    value_empty(&field->default_value);
    value_empty(&field->current_value);
    return field;
}

static int runtime_apply_state(Runtime *runtime, RtProfile *profile, char *error, size_t error_cap)
{
    int i;
    int j;

    (void)error_cap;

    for (i = 0; i < profile->module_count; ++i) {
        RtModule *module;
        module = &profile->modules[i];
        for (j = 0; j < module->field_count; ++j) {
            module->fields[j].current_value = module->fields[j].default_value;
        }
    }

    if (profile->current_state_sym == 0) {
        return 1;
    }

    for (i = 0; i < profile->patch_count; ++i) {
        RtPatch *patch;
        RtModule *module;
        RtField *field;

        patch = &profile->patches[i];
        if (patch->state_sym != profile->current_state_sym) {
            continue;
        }

        module = runtime_find_module_mut(profile, patch->module_sym);
        if (module == (RtModule *)0) {
            sprintf(error, "state patch references unknown module");
            return 0;
        }

        field = runtime_ensure_field(module, patch->key_sym, error);
        if (field == (RtField *)0) {
            return 0;
        }

        field->current_value = patch->value;
    }

    (void)runtime;
    return 1;
}

static int runtime_parse_direct_assignment(Runtime *runtime, RtProfile *profile, const char *text, char *error)
{
    const char *dot;
    const char *eq;
    int module_sym;
    int key_sym;
    int value_sym;
    RtModule *module;
    RtField *field;
    CplValue value;
    char module_buf[128];
    char key_buf[128];
    char value_buf[128];
    int module_len;
    int key_len;
    int value_len;

    dot = strchr(text, '.');
    eq = strchr(text, '=');
    if (dot == (const char *)0 || eq == (const char *)0 || dot > eq) {
        sprintf(error, "unsupported action '%s'", text);
        return 0;
    }

    module_len = (int)(dot - text);
    key_len = (int)(eq - dot - 1);
    value_len = (int)strlen(eq + 1);
    if (module_len <= 0 || key_len <= 0 || value_len <= 0 ||
        module_len >= (int)sizeof(module_buf) ||
        key_len >= (int)sizeof(key_buf) ||
        value_len >= (int)sizeof(value_buf)) {
        sprintf(error, "malformed action '%s'", text);
        return 0;
    }

    memcpy(module_buf, text, (size_t)module_len);
    module_buf[module_len] = '\0';
    memcpy(key_buf, dot + 1, (size_t)key_len);
    key_buf[key_len] = '\0';
    memcpy(value_buf, eq + 1, (size_t)value_len);
    value_buf[value_len] = '\0';

    module_sym = symtab_intern(runtime->symtab, module_buf);
    key_sym = symtab_intern(runtime->symtab, key_buf);
    value_sym = symtab_intern(runtime->symtab, value_buf);
    if (module_sym == 0 || key_sym == 0 || value_sym == 0) {
        sprintf(error, "symbol table exhausted while handling action");
        return 0;
    }

    module = runtime_find_module_mut(profile, module_sym);
    if (module == (RtModule *)0) {
        sprintf(error, "action references unknown module '%s'", module_buf);
        return 0;
    }

    field = runtime_ensure_field(module, key_sym, error);
    if (field == (RtField *)0) {
        return 0;
    }

    value_from_symbol(runtime->symtab, value_sym, &value);
    field->current_value = value;
    return 1;
}

static int runtime_execute_action(Runtime *runtime, RtProfile *profile, int action_sym, char *error, size_t error_cap)
{
    const char *text;

    text = symtab_get(runtime->symtab, action_sym);

    if (strncmp(text, "enter ", 6) == 0) {
        int state_sym;
        state_sym = symtab_intern(runtime->symtab, text + 6);
        if (state_sym == 0) {
            sprintf(error, "symbol table exhausted while entering state");
            return 0;
        }
        profile->current_state_sym = state_sym;
        return runtime_apply_state(runtime, profile, error, error_cap);
    }

    if (strncmp(text, "exit ", 5) == 0) {
        int state_sym;
        state_sym = symtab_intern(runtime->symtab, text + 5);
        if (state_sym == 0) {
            sprintf(error, "symbol table exhausted while exiting state");
            return 0;
        }
        if (profile->current_state_sym == state_sym) {
            profile->current_state_sym = 0;
            return runtime_apply_state(runtime, profile, error, error_cap);
        }
        return 1;
    }

    (void)error_cap;
    return runtime_parse_direct_assignment(runtime, profile, text, error);
}

int runtime_begin_profile(Runtime *runtime, int name_sym, int host_sym, char *error, size_t error_cap)
{
    RtProfile *profile;

    if (runtime->profile_count >= CPL_RT_MAX_PROFILES) {
        sprintf(error, "runtime profile capacity exceeded");
        (void)error_cap;
        return 0;
    }

    profile = &runtime->profiles[runtime->profile_count];
    runtime_zero_profile(profile);
    profile->name_sym = name_sym;
    profile->host_sym = host_sym;
    runtime->current_profile_index = runtime->profile_count;
    ++runtime->profile_count;
    return 1;
}

int runtime_set_target(Runtime *runtime, int target_sym, char *error, size_t error_cap)
{
    RtProfile *profile;
    (void)error;
    (void)error_cap;
    profile = runtime_current_profile(runtime);
    if (profile == (RtProfile *)0) {
        return 0;
    }
    profile->target_sym = target_sym;
    return 1;
}

int runtime_begin_module(Runtime *runtime, int module_sym, int preset_sym, char *error, size_t error_cap)
{
    RtProfile *profile;
    RtModule *module;

    (void)error_cap;

    profile = runtime_current_profile(runtime);
    if (profile == (RtProfile *)0) {
        sprintf(error, "no active profile for module");
        return 0;
    }
    if (profile->module_count >= CPL_RT_MAX_MODULES) {
        sprintf(error, "runtime module capacity exceeded");
        return 0;
    }

    module = &profile->modules[profile->module_count];
    memset(module, 0, sizeof(*module));
    module->name_sym = module_sym;
    module->preset_sym = preset_sym;
    profile->loading_module_index = profile->module_count;
    ++profile->module_count;
    return 1;
}

int runtime_set_default_field(Runtime *runtime, int key_sym, int value_sym, char *error, size_t error_cap)
{
    RtProfile *profile;
    RtModule *module;
    RtField *field;
    CplValue value;

    (void)error_cap;

    profile = runtime_current_profile(runtime);
    if (profile == (RtProfile *)0 || profile->loading_module_index < 0) {
        sprintf(error, "no active module for default field");
        return 0;
    }

    module = &profile->modules[profile->loading_module_index];
    field = runtime_ensure_field(module, key_sym, error);
    if (field == (RtField *)0) {
        return 0;
    }
    value_from_symbol(runtime->symtab, value_sym, &value);
    field->default_value = value;
    field->current_value = value;
    return 1;
}

int runtime_end_module(Runtime *runtime, char *error, size_t error_cap)
{
    RtProfile *profile;

    (void)error;
    (void)error_cap;

    profile = runtime_current_profile(runtime);
    if (profile == (RtProfile *)0) {
        return 0;
    }
    profile->loading_module_index = -1;
    return 1;
}

int runtime_begin_state(Runtime *runtime, int state_sym, char *error, size_t error_cap)
{
    RtProfile *profile;

    (void)error;
    (void)error_cap;
    profile = runtime_current_profile(runtime);
    if (profile == (RtProfile *)0) {
        return 0;
    }
    profile->loading_state_sym = state_sym;
    return 1;
}

int runtime_begin_patch(Runtime *runtime, int module_sym, char *error, size_t error_cap)
{
    RtProfile *profile;

    (void)error;
    (void)error_cap;
    profile = runtime_current_profile(runtime);
    if (profile == (RtProfile *)0) {
        return 0;
    }
    profile->loading_patch_module_sym = module_sym;
    return 1;
}

int runtime_set_patch_field(Runtime *runtime, int key_sym, int value_sym, char *error, size_t error_cap)
{
    RtProfile *profile;
    RtPatch *patch;

    (void)error_cap;

    profile = runtime_current_profile(runtime);
    if (profile == (RtProfile *)0) {
        sprintf(error, "no active profile for state patch");
        return 0;
    }
    if (profile->patch_count >= CPL_RT_MAX_PATCHES) {
        sprintf(error, "runtime patch capacity exceeded");
        return 0;
    }

    patch = &profile->patches[profile->patch_count++];
    patch->state_sym = profile->loading_state_sym;
    patch->module_sym = profile->loading_patch_module_sym;
    patch->key_sym = key_sym;
    value_from_symbol(runtime->symtab, value_sym, &patch->value);
    return 1;
}

int runtime_end_patch(Runtime *runtime, char *error, size_t error_cap)
{
    RtProfile *profile;

    (void)error;
    (void)error_cap;
    profile = runtime_current_profile(runtime);
    if (profile == (RtProfile *)0) {
        return 0;
    }
    profile->loading_patch_module_sym = 0;
    return 1;
}

int runtime_end_state(Runtime *runtime, char *error, size_t error_cap)
{
    RtProfile *profile;

    (void)error;
    (void)error_cap;
    profile = runtime_current_profile(runtime);
    if (profile == (RtProfile *)0) {
        return 0;
    }
    profile->loading_state_sym = 0;
    return 1;
}

int runtime_add_rule(Runtime *runtime, int cond_sym, int action_sym, char *error, size_t error_cap)
{
    RtProfile *profile;
    RtRule *rule;

    (void)error_cap;

    profile = runtime_current_profile(runtime);
    if (profile == (RtProfile *)0) {
        sprintf(error, "no active profile for rule");
        return 0;
    }
    if (profile->rule_count >= CPL_RT_MAX_RULES) {
        sprintf(error, "runtime rule capacity exceeded");
        return 0;
    }

    rule = &profile->rules[profile->rule_count++];
    rule->cond_sym = cond_sym;
    rule->action_sym = action_sym;
    return 1;
}

int runtime_end_profile(Runtime *runtime, char *error, size_t error_cap)
{
    RtProfile *profile;

    profile = runtime_current_profile(runtime);
    if (profile == (RtProfile *)0) {
        sprintf(error, "no active profile to end");
        (void)error_cap;
        return 0;
    }
    runtime->current_profile_index = -1;
    return 1;
}

int runtime_find_profile(const Runtime *runtime, int name_sym)
{
    int i;
    for (i = 0; i < runtime->profile_count; ++i) {
        if (runtime->profiles[i].name_sym == name_sym) {
            return i;
        }
    }
    return -1;
}

int runtime_dispatch_event(Runtime *runtime, int profile_index, int event_sym, char *error, size_t error_cap)
{
    RtProfile *profile;
    int i;

    if (profile_index < 0 || profile_index >= runtime->profile_count) {
        sprintf(error, "profile index out of range");
        return 0;
    }

    profile = &runtime->profiles[profile_index];
    for (i = 0; i < profile->rule_count; ++i) {
        if (profile->rules[i].cond_sym == event_sym) {
            if (!runtime_execute_action(runtime, profile, profile->rules[i].action_sym, error, error_cap)) {
                return 0;
            }
        }
    }

    return 1;
}

void runtime_dump(const Runtime *runtime, FILE *out)
{
    int i;
    for (i = 0; i < runtime->profile_count; ++i) {
        const RtProfile *profile;
        int m;
        int r;

        profile = &runtime->profiles[i];
        fprintf(out, "profile (%s) on (%s)\n",
            symtab_get(runtime->symtab, profile->name_sym),
            symtab_get(runtime->symtab, profile->host_sym));
        fprintf(out, "  target: (%s)\n", symtab_get(runtime->symtab, profile->target_sym));
        fprintf(out, "  active_state: (%s)\n", symtab_get(runtime->symtab, profile->current_state_sym));

        for (m = 0; m < profile->module_count; ++m) {
            const RtModule *module;
            int f;
            module = &profile->modules[m];
            fprintf(out, "  %s: (%s)\n",
                symtab_get(runtime->symtab, module->name_sym),
                symtab_get(runtime->symtab, module->preset_sym));
            for (f = 0; f < module->field_count; ++f) {
                const RtField *field;
                char current_text[64];
                char default_text[64];
                const char *current_kind;
                const char *default_kind;

                field = &module->fields[f];
                value_format(&field->current_value, runtime->symtab, current_text, sizeof(current_text));
                value_format(&field->default_value, runtime->symtab, default_text, sizeof(default_text));
                if (field->current_value.kind == CPL_VALUE_FIXED) {
                    current_kind = "fixed";
                } else if (field->current_value.kind == CPL_VALUE_EMPTY) {
                    current_kind = "empty";
                } else {
                    current_kind = "symbol";
                }
                if (field->default_value.kind == CPL_VALUE_FIXED) {
                    default_kind = "fixed";
                } else if (field->default_value.kind == CPL_VALUE_EMPTY) {
                    default_kind = "empty";
                } else {
                    default_kind = "symbol";
                }
                fprintf(out, "    %s=%s <%s> [default=%s <%s>]\n",
                    symtab_get(runtime->symtab, field->key_sym),
                    current_text,
                    current_kind,
                    default_text,
                    default_kind);
            }
        }

        for (r = 0; r < profile->rule_count; ++r) {
            fprintf(out, "  rule: on (%s): _perform:execute_ (%s)\n",
                symtab_get(runtime->symtab, profile->rules[r].cond_sym),
                symtab_get(runtime->symtab, profile->rules[r].action_sym));
        }
    }
}
