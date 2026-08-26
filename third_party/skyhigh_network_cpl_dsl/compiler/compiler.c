#include "compiler.h"

#include <stdio.h>

int compiler_build_ir(const Program *program, IrProgram *ir, char *error, size_t error_cap)
{
    const ProfileDecl *profile;

    ir->count = 0;
    profile = program->profiles;

    while (profile != (const ProfileDecl *)0) {
        const ModuleDecl *module;
        const StateDecl *state;
        const RuleDecl *rule;

        if (!ir_emit(ir, IR_BEGIN_PROFILE, profile->name_sym, profile->host_sym, 0, error, error_cap)) {
            return 0;
        }
        if (profile->target_sym != 0) {
            if (!ir_emit(ir, IR_SET_TARGET, profile->target_sym, 0, 0, error, error_cap)) {
                return 0;
            }
        }

        module = profile->modules;
        while (module != (const ModuleDecl *)0) {
            const Assign *field;
            if (!ir_emit(ir, IR_BEGIN_MODULE, module->name_sym, module->preset_sym, 0, error, error_cap)) {
                return 0;
            }
            field = module->fields;
            while (field != (const Assign *)0) {
                if (!ir_emit(ir, IR_SET_FIELD, field->key_sym, field->value_sym, 0, error, error_cap)) {
                    return 0;
                }
                field = field->next;
            }
            if (!ir_emit(ir, IR_END_MODULE, 0, 0, 0, error, error_cap)) {
                return 0;
            }
            module = module->next;
        }

        state = profile->states;
        while (state != (const StateDecl *)0) {
            const StatePatch *patch;
            if (!ir_emit(ir, IR_BEGIN_STATE, state->name_sym, 0, 0, error, error_cap)) {
                return 0;
            }
            patch = state->patches;
            while (patch != (const StatePatch *)0) {
                const Assign *field;
                if (!ir_emit(ir, IR_BEGIN_PATCH, patch->module_sym, 0, 0, error, error_cap)) {
                    return 0;
                }
                field = patch->fields;
                while (field != (const Assign *)0) {
                    if (!ir_emit(ir, IR_SET_FIELD, field->key_sym, field->value_sym, 0, error, error_cap)) {
                        return 0;
                    }
                    field = field->next;
                }
                if (!ir_emit(ir, IR_END_PATCH, 0, 0, 0, error, error_cap)) {
                    return 0;
                }
                patch = patch->next;
            }
            if (!ir_emit(ir, IR_END_STATE, 0, 0, 0, error, error_cap)) {
                return 0;
            }
            state = state->next;
        }

        rule = profile->rules;
        while (rule != (const RuleDecl *)0) {
            if (!ir_emit(ir, IR_RULE, rule->cond_sym, rule->action_sym, 0, error, error_cap)) {
                return 0;
            }
            rule = rule->next;
        }

        if (!ir_emit(ir, IR_END_PROFILE, 0, 0, 0, error, error_cap)) {
            return 0;
        }
        profile = profile->next;
    }

    return 1;
}
