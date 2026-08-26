
#include "vm.h"

#include <stdio.h>
#include <string.h>

static const char *gk_vm_value_string(const GK_Value *value)
{
    switch (value->kind)
    {
        case GK_VALUE_STRING:
        case GK_VALUE_IDENT:
            return value->str_value ? value->str_value : "";
        case GK_VALUE_BOOL:
            return value->int_value ? "true" : "false";
        case GK_VALUE_INT:
        default:
            return "";
    }
}

static int gk_vm_find_object(const GK_BytecodeProgram *program, const char *object_name)
{
    int i;
    for (i = 0; i < program->object_count; ++i)
    {
        const GK_BcObject *object;
        object = &program->objects[i];
        if (gk_streq(program->consts[object->name_id].text, object_name))
        {
            return i;
        }
    }
    return GK_ERROR;
}

static int gk_vm_find_event(const GK_BytecodeProgram *program, int object_index, const char *event_name)
{
    int i;
    const GK_BcObject *object;
    object = &program->objects[object_index];
    for (i = 0; i < object->event_count; ++i)
    {
        const GK_BcEvent *event;
        event = &program->events[object->event_start + i];
        if (gk_streq(program->consts[event->name_id].text, event_name))
        {
            return object->event_start + i;
        }
    }
    return GK_ERROR;
}

static int gk_vm_run_event_index(GK_VM *vm, GK_Runtime *runtime, const GK_BoundProgram *bound, int object_index, int event_index, GK_Error *error)
{
    const GK_BytecodeProgram *program;
    const GK_BcEvent *event;
    GK_Frame frame;
    int pc;

    if (runtime->emit_depth >= GK_MAX_EVENT_DEPTH)
    {
        gk_error_set(error, 0, 0, "event recursion limit reached %s%s", "", "");
        return GK_ERROR;
    }

    program = bound->program;
    memset(&frame, 0, sizeof(frame));
    frame.bound_program = bound;
    frame.program = program;
    frame.runtime = runtime;
    frame.object_index = object_index;
    frame.event_index = event_index;

    runtime->emit_depth += 1;
    event = &program->events[event_index];
    pc = event->pc_start;

    while (pc < event->pc_end)
    {
        const GK_BoundInstruction *instr;
        instr = &bound->instructions[pc];
        vm->last_pc = pc;

        if (runtime->trace_enabled)
        {
            printf("trace pc=%d op=%s symbol=%s\n",
                   pc,
                   gk_opcode_name((GK_Opcode)instr->opcode),
                   instr->symbol_name ? instr->symbol_name : "-");
        }

        switch (instr->opcode)
        {
            case GK_OP_RULE:
            {
                int predicate_result;
                predicate_result = 1;
                if (instr->call_fn)
                {
                    GK_Value args[GK_MAX_ARGS];
                    GK_Value out_value;
                    int i;

                    for (i = 0; i < instr->arg_count; ++i)
                    {
                        gk_runtime_resolve_value(&frame, &program->values[instr->arg_base + i], &args[i]);
                    }

                    memset(&out_value, 0, sizeof(out_value));
                    if (instr->call_fn(runtime, &frame, args, instr->arg_count, &out_value, instr->user_data) != GK_OK)
                    {
                        runtime->emit_depth -= 1;
                        gk_error_set(error, 0, 0, "predicate call failed %s%s", instr->symbol_name ? instr->symbol_name : "", "");
                        return GK_ERROR;
                    }
                    predicate_result = gk_value_truthy(&out_value);
                }

                if (instr->flags)
                {
                    predicate_result = !predicate_result;
                }

                if (!predicate_result)
                {
                    pc = instr->aux;
                    continue;
                }
                break;
            }

            case GK_OP_SELF:
            {
                GK_Value args[GK_MAX_ARGS];
                int i;

                for (i = 0; i < instr->arg_count; ++i)
                {
                    gk_runtime_resolve_value(&frame, &program->values[instr->arg_base + i], &args[i]);
                }

                if (instr->self_fn(runtime, &frame, args, instr->arg_count, instr->user_data) != GK_OK)
                {
                    runtime->emit_depth -= 1;
                    gk_error_set(error, 0, 0, "self binding failed %s%s", instr->symbol_name ? instr->symbol_name : "", "");
                    return GK_ERROR;
                }
                break;
            }

            case GK_OP_SYSTEM:
            {
                GK_Value args[GK_MAX_ARGS];
                int i;

                for (i = 0; i < instr->arg_count; ++i)
                {
                    gk_runtime_resolve_value(&frame, &program->values[instr->arg_base + i], &args[i]);
                }

                if (instr->system_fn(runtime, &frame, args, instr->arg_count, instr->user_data) != GK_OK)
                {
                    runtime->emit_depth -= 1;
                    gk_error_set(error, 0, 0, "system binding failed %s%s", instr->symbol_name ? instr->symbol_name : "", "");
                    return GK_ERROR;
                }
                break;
            }

            case GK_OP_CALL:
            {
                GK_Value args[GK_MAX_ARGS];
                GK_Value out_value;
                int i;

                for (i = 0; i < instr->arg_count; ++i)
                {
                    gk_runtime_resolve_value(&frame, &program->values[instr->arg_base + i], &args[i]);
                }

                memset(&out_value, 0, sizeof(out_value));
                if (instr->call_fn(runtime, &frame, args, instr->arg_count, &out_value, instr->user_data) != GK_OK)
                {
                    runtime->emit_depth -= 1;
                    gk_error_set(error, 0, 0, "call binding failed %s%s", instr->symbol_name ? instr->symbol_name : "", "");
                    return GK_ERROR;
                }
                break;
            }

            case GK_OP_EMIT:
            {
                GK_Value args[GK_MAX_ARGS];
                const char *target_object;
                const char *target_event;
                int target_object_index;
                int target_event_index;
                int i;

                for (i = 0; i < instr->arg_count; ++i)
                {
                    gk_runtime_resolve_value(&frame, &program->values[instr->arg_base + i], &args[i]);
                }

                if (instr->arg_count == 1)
                {
                    target_object_index = object_index;
                    target_event = gk_vm_value_string(&args[0]);
                }
                else
                {
                    target_object = gk_vm_value_string(&args[0]);
                    target_event = gk_vm_value_string(&args[1]);
                    target_object_index = gk_vm_find_object(program, target_object);
                    if (target_object_index < 0)
                    {
                        runtime->emit_depth -= 1;
                        gk_error_set(error, 0, 0, "emit target object not found %s%s", target_object, "");
                        return GK_ERROR;
                    }
                }

                target_event_index = gk_vm_find_event(program, target_object_index, target_event);
                if (target_event_index < 0)
                {
                    runtime->emit_depth -= 1;
                    gk_error_set(error, 0, 0, "emit target event not found %s%s", target_event, "");
                    return GK_ERROR;
                }

                if (gk_vm_run_event_index(vm, runtime, bound, target_object_index, target_event_index, error) != GK_OK)
                {
                    runtime->emit_depth -= 1;
                    return GK_ERROR;
                }

                if (runtime->halted)
                {
                    runtime->emit_depth -= 1;
                    return GK_OK;
                }
                break;
            }

            case GK_OP_HALT:
                runtime->halted = 1;
                runtime->emit_depth -= 1;
                return GK_OK;

            case GK_OP_END_RULE:
                break;

            case GK_OP_END_EVENT:
                runtime->emit_depth -= 1;
                return GK_OK;

            default:
                runtime->emit_depth -= 1;
                gk_error_set(error, 0, 0, "unknown opcode %s%s", "", "");
                return GK_ERROR;
        }

        if (runtime->halted)
        {
            runtime->emit_depth -= 1;
            return GK_OK;
        }

        pc += 1;
    }

    runtime->emit_depth -= 1;
    return GK_OK;
}

void gk_vm_init(GK_VM *vm)
{
    vm->last_pc = 0;
}

int gk_vm_run_event(GK_VM *vm, GK_Runtime *runtime, const GK_BoundProgram *bound, const char *object_name, const char *event_name, GK_Error *error)
{
    const GK_BytecodeProgram *program;
    int object_index;
    int event_index;

    runtime->halted = 0;
    runtime->emit_depth = 0;

    program = bound->program;
    object_index = gk_vm_find_object(program, object_name);
    if (object_index < 0)
    {
        gk_error_set(error, 0, 0, "object not found %s%s", object_name, "");
        return GK_ERROR;
    }

    event_index = gk_vm_find_event(program, object_index, event_name);
    if (event_index < 0)
    {
        gk_error_set(error, 0, 0, "event not found %s%s", event_name, "");
        return GK_ERROR;
    }

    return gk_vm_run_event_index(vm, runtime, bound, object_index, event_index, error);
}
