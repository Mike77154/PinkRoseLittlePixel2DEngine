#include "vm.h"

#include <stdio.h>

int vm_load(const Bytecode *bc, Runtime *runtime, char *error, size_t error_cap)
{
    int ip;

    for (ip = 0; ip + 3 < bc->count; ip += 4) {
        int op;
        int a;
        int b;
        int c;

        op = bc->words[ip];
        a = bc->words[ip + 1];
        b = bc->words[ip + 2];
        c = bc->words[ip + 3];

        (void)c;

        switch ((Opcode)op) {
        case OP_BEGIN_PROFILE:
            if (!runtime_begin_profile(runtime, a, b, error, error_cap)) {
                return 0;
            }
            break;
        case OP_SET_TARGET:
            if (!runtime_set_target(runtime, a, error, error_cap)) {
                return 0;
            }
            break;
        case OP_BEGIN_MODULE:
            if (!runtime_begin_module(runtime, a, b, error, error_cap)) {
                return 0;
            }
            break;
        case OP_SET_FIELD: {
            RtProfile *profile;
            profile = &runtime->profiles[runtime->current_profile_index];
            if (profile->loading_patch_module_sym != 0) {
                if (!runtime_set_patch_field(runtime, a, b, error, error_cap)) {
                    return 0;
                }
            } else {
                if (!runtime_set_default_field(runtime, a, b, error, error_cap)) {
                    return 0;
                }
            }
            } break;
        case OP_END_MODULE:
            if (!runtime_end_module(runtime, error, error_cap)) {
                return 0;
            }
            break;
        case OP_BEGIN_STATE:
            if (!runtime_begin_state(runtime, a, error, error_cap)) {
                return 0;
            }
            break;
        case OP_BEGIN_PATCH:
            if (!runtime_begin_patch(runtime, a, error, error_cap)) {
                return 0;
            }
            break;
        case OP_END_PATCH:
            if (!runtime_end_patch(runtime, error, error_cap)) {
                return 0;
            }
            break;
        case OP_END_STATE:
            if (!runtime_end_state(runtime, error, error_cap)) {
                return 0;
            }
            break;
        case OP_RULE:
            if (!runtime_add_rule(runtime, a, b, error, error_cap)) {
                return 0;
            }
            break;
        case OP_END_PROFILE:
            if (!runtime_end_profile(runtime, error, error_cap)) {
                return 0;
            }
            break;
        case OP_HALT:
            return 1;
        default:
            sprintf(error, "unknown opcode %d", op);
            return 0;
        }
    }

    sprintf(error, "bytecode terminated without OP_HALT");
    return 0;
}
