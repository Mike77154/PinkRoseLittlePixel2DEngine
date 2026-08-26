#include "semantics.h"

#include <stdio.h>
#include <string.h>

static int semantics_set_error(char *error, size_t error_cap, const char *message)
{
    (void)error_cap;
    sprintf(error, "%s", message);
    return 0;
}

static int semantics_text_equals_sym(const Symtab *symtab, int sym, const char *text, int length)
{
    const char *stored;
    int stored_length;

    stored = symtab_get(symtab, sym);
    stored_length = (int)strlen(stored);
    if (stored_length != length) {
        return 0;
    }
    return strncmp(stored, text, (size_t)length) == 0;
}

static int semantics_profile_has_module_text(const ProfileDecl *profile, const Symtab *symtab, const char *text, int length)
{
    const ModuleDecl *module;

    module = profile->modules;
    while (module != (const ModuleDecl *)0) {
        if (semantics_text_equals_sym(symtab, module->name_sym, text, length)) {
            return 1;
        }
        module = module->next;
    }
    return 0;
}

static int semantics_profile_has_module_sym(const ProfileDecl *profile, int module_sym)
{
    const ModuleDecl *module;

    module = profile->modules;
    while (module != (const ModuleDecl *)0) {
        if (module->name_sym == module_sym) {
            return 1;
        }
        module = module->next;
    }
    return 0;
}

static int semantics_profile_has_state_text(const ProfileDecl *profile, const Symtab *symtab, const char *text)
{
    const StateDecl *state;
    int length;

    length = (int)strlen(text);
    state = profile->states;
    while (state != (const StateDecl *)0) {
        if (semantics_text_equals_sym(symtab, state->name_sym, text, length)) {
            return 1;
        }
        state = state->next;
    }
    return 0;
}

static int semantics_check_duplicate_modules(const ProfileDecl *profile, const Symtab *symtab, char *error, size_t error_cap)
{
    const ModuleDecl *a;

    (void)error_cap;
    a = profile->modules;
    while (a != (const ModuleDecl *)0) {
        const ModuleDecl *b;
        b = a->next;
        while (b != (const ModuleDecl *)0) {
            if (a->name_sym == b->name_sym) {
                sprintf(error, "semantic error: duplicate module '%s'", symtab_get(symtab, a->name_sym));
                return 0;
            }
            b = b->next;
        }
        a = a->next;
    }
    return 1;
}

static int semantics_check_duplicate_states(const ProfileDecl *profile, const Symtab *symtab, char *error, size_t error_cap)
{
    const StateDecl *a;

    (void)error_cap;
    a = profile->states;
    while (a != (const StateDecl *)0) {
        const StateDecl *b;
        b = a->next;
        while (b != (const StateDecl *)0) {
            if (a->name_sym == b->name_sym) {
                sprintf(error, "semantic error: duplicate state '%s'", symtab_get(symtab, a->name_sym));
                return 0;
            }
            b = b->next;
        }
        a = a->next;
    }
    return 1;
}

static int semantics_check_duplicate_assigns(const Assign *assigns, const Symtab *symtab, char *error, size_t error_cap)
{
    const Assign *a;

    (void)error_cap;
    a = assigns;
    while (a != (const Assign *)0) {
        const Assign *b;
        b = a->next;
        while (b != (const Assign *)0) {
            if (a->key_sym == b->key_sym) {
                sprintf(error, "semantic error: duplicate field '%s'", symtab_get(symtab, a->key_sym));
                return 0;
            }
            b = b->next;
        }
        a = a->next;
    }
    return 1;
}

static int semantics_check_action(const ProfileDecl *profile, const Symtab *symtab, int action_sym, char *error, size_t error_cap)
{
    const char *action;
    const char *dot;
    const char *eq;
    int module_len;
    int key_len;
    int value_len;

    (void)error_cap;
    action = symtab_get(symtab, action_sym);
    if (action[0] == '\0') {
        return semantics_set_error(error, error_cap, "semantic error: empty rule action");
    }

    if (strncmp(action, "enter ", 6) == 0) {
        if (action[6] == '\0') {
            return semantics_set_error(error, error_cap, "semantic error: empty enter-state action");
        }
        if (!semantics_profile_has_state_text(profile, symtab, action + 6)) {
            sprintf(error, "semantic error: action enters unknown state '%s'", action + 6);
            return 0;
        }
        return 1;
    }

    if (strncmp(action, "exit ", 5) == 0) {
        if (action[5] == '\0') {
            return semantics_set_error(error, error_cap, "semantic error: empty exit-state action");
        }
        if (!semantics_profile_has_state_text(profile, symtab, action + 5)) {
            sprintf(error, "semantic error: action exits unknown state '%s'", action + 5);
            return 0;
        }
        return 1;
    }

    dot = strchr(action, '.');
    eq = strchr(action, '=');
    if (dot == (const char *)0 || eq == (const char *)0 || dot > eq) {
        sprintf(error, "semantic error: unsupported action '%s'", action);
        return 0;
    }

    module_len = (int)(dot - action);
    key_len = (int)(eq - dot - 1);
    value_len = (int)strlen(eq + 1);
    if (module_len <= 0 || key_len <= 0 || value_len <= 0) {
        sprintf(error, "semantic error: malformed assignment action '%s'", action);
        return 0;
    }

    if (!semantics_profile_has_module_text(profile, symtab, action, module_len)) {
        sprintf(error, "semantic error: action references unknown module in '%s'", action);
        return 0;
    }

    return 1;
}

static int semantics_check_profile(const ProfileDecl *profile, const Symtab *symtab, char *error, size_t error_cap)
{
    const ModuleDecl *module;
    const StateDecl *state;
    const RuleDecl *rule;

    if (profile->name_sym == 0 || profile->host_sym == 0) {
        return semantics_set_error(error, error_cap, "semantic error: profile requires name and host");
    }

    if (!semantics_check_duplicate_modules(profile, symtab, error, error_cap)) {
        return 0;
    }
    if (!semantics_check_duplicate_states(profile, symtab, error, error_cap)) {
        return 0;
    }

    module = profile->modules;
    while (module != (const ModuleDecl *)0) {
        if (!semantics_check_duplicate_assigns(module->fields, symtab, error, error_cap)) {
            return 0;
        }
        module = module->next;
    }

    state = profile->states;
    while (state != (const StateDecl *)0) {
        const StatePatch *patch;
        patch = state->patches;
        while (patch != (const StatePatch *)0) {
            if (!semantics_profile_has_module_sym(profile, patch->module_sym)) {
                sprintf(error, "semantic error: state '%s' patches unknown module '%s'",
                    symtab_get(symtab, state->name_sym),
                    symtab_get(symtab, patch->module_sym));
                return 0;
            }
            if (!semantics_check_duplicate_assigns(patch->fields, symtab, error, error_cap)) {
                return 0;
            }
            patch = patch->next;
        }
        state = state->next;
    }

    rule = profile->rules;
    while (rule != (const RuleDecl *)0) {
        if (rule->cond_sym == 0) {
            return semantics_set_error(error, error_cap, "semantic error: empty rule condition");
        }
        if (!semantics_check_action(profile, symtab, rule->action_sym, error, error_cap)) {
            return 0;
        }
        rule = rule->next;
    }

    return 1;
}

int semantics_check_program(const Program *program, const Symtab *symtab, char *error, size_t error_cap)
{
    const ProfileDecl *profile;

    if (program->profiles == (ProfileDecl *)0) {
        return semantics_set_error(error, error_cap, "semantic error: program has no profiles");
    }

    profile = program->profiles;
    while (profile != (const ProfileDecl *)0) {
        const ProfileDecl *other;
        other = profile->next;
        while (other != (const ProfileDecl *)0) {
            if (profile->name_sym == other->name_sym) {
                sprintf(error, "semantic error: duplicate profile '%s'", symtab_get(symtab, profile->name_sym));
                return 0;
            }
            other = other->next;
        }
        if (!semantics_check_profile(profile, symtab, error, error_cap)) {
            return 0;
        }
        profile = profile->next;
    }

    return 1;
}
