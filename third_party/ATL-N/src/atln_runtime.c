#include "atln/atln_runtime.h"

static void atln_clear_lane(ATLN_Lane *lane)
{
    int i;
    if (lane == 0) {
        return;
    }
    lane->active = ATLN_FALSE;
    lane->finished = ATLN_FALSE;
    lane->pc = 0;
    lane->wait_kind = ATLN_WAIT_NONE;
    lane->wake_time = 0;
    lane->interp_ticket = -1;
    lane->join_id = -1;
    lane->frame_top = 0;
    i = 0;
    while (i < ATLN_MAX_LOOP_SLOTS) {
        lane->loop_counts[i] = 0;
        i = i + 1;
    }
}

void atln_instance_storage_clear(ATLN_InstanceStorage *storage)
{
    int i;
    if (storage == 0) {
        return;
    }
    i = 0;
    while (i < storage->lane_capacity) {
        atln_clear_lane(&storage->lanes[i]);
        i = i + 1;
    }
    i = 0;
    while (i < storage->join_capacity) {
        storage->joins[i].pending = 0;
        i = i + 1;
    }
}

static ATLN_Result atln_runtime_eval_value(ATLN_Instance *instance, ATLN_Value value, ATLN_Fixed *out_value)
{
    if (out_value == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (value.kind == ATLN_VALUE_FIXED || value.kind == ATLN_VALUE_INT || value.kind == ATLN_VALUE_BOOL) {
        *out_value = value.fixed_value;
        return ATLN_OK;
    }
    if (instance != 0 && instance->host.eval_expr != 0) {
        return instance->host.eval_expr(instance->host.user, value, out_value);
    }
    *out_value = 0;
    return ATLN_OK;
}

static ATLN_Fixed atln_lane_frame_start(const ATLN_Instance *instance, const ATLN_Lane *lane)
{
    if (lane != 0 && lane->frame_top > 0) {
        return lane->frames[lane->frame_top - 1].start_time;
    }
    if (instance != 0) {
        return instance->shown_start;
    }
    return 0;
}

static ATLN_Result atln_dispatch_symbol_event(ATLN_Instance *instance, ATLN_Lane *lane, int event_symbol)
{
    int i;
    const ATLN_EventHandler *handler;
    ATLN_Span event_name;
    if (instance == 0 || instance->transform == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    i = 0;
    while (i < instance->transform->handler_count) {
        handler = &instance->program->handlers[instance->transform->handler_first + i];
        if (handler->event_symbol == event_symbol) {
            if (lane != 0) {
                lane->pc = handler->entry_pc;
                lane->wait_kind = ATLN_WAIT_NONE;
                lane->interp_ticket = -1;
            }
            return ATLN_OK;
        }
        i = i + 1;
    }
    event_name = atln_symtab_name(&instance->program->symtab, event_symbol);
    if (instance->host.emit_event != 0) {
        return instance->host.emit_event(instance->host.user, instance->target_id, event_name);
    }
    return ATLN_OK;
}

static ATLN_Bool atln_lane_wait_ready(ATLN_Instance *instance, ATLN_Lane *lane, ATLN_Result *out_result)
{
    ATLN_Bool done;
    ATLN_Result r;
    if (lane->wait_kind == ATLN_WAIT_NONE) {
        return ATLN_TRUE;
    }
    if (lane->wait_kind == ATLN_WAIT_TIME) {
        if (instance->now >= lane->wake_time) {
            lane->wait_kind = ATLN_WAIT_NONE;
            return ATLN_TRUE;
        }
        return ATLN_FALSE;
    }
    if (lane->wait_kind == ATLN_WAIT_JOIN) {
        if (lane->join_id >= 0 && lane->join_id < instance->storage.join_capacity && instance->storage.joins[lane->join_id].pending <= 0) {
            lane->wait_kind = ATLN_WAIT_NONE;
            lane->join_id = -1;
            return ATLN_TRUE;
        }
        return ATLN_FALSE;
    }
    if (lane->wait_kind == ATLN_WAIT_INTERP) {
        done = ATLN_TRUE;
        if (instance->host.poll_interpolation != 0) {
            r = instance->host.poll_interpolation(instance->host.user, lane->interp_ticket, &done);
            if (r != ATLN_OK) {
                *out_result = r;
                return ATLN_FALSE;
            }
        }
        if (done) {
            lane->wait_kind = ATLN_WAIT_NONE;
            lane->interp_ticket = -1;
            return ATLN_TRUE;
        }
        return ATLN_FALSE;
    }
    if (lane->wait_kind == ATLN_WAIT_EVENT) {
        return ATLN_FALSE;
    }
    return ATLN_TRUE;
}

static ATLN_Result atln_instance_init_common(ATLN_Instance *instance, const ATLN_Program *program, const ATLN_TransformInfo *transform, int entry_pc, int target_id, const ATLN_Host *host, const ATLN_InstanceStorage *storage)
{
    if (instance == 0 || program == 0 || storage == 0 || storage->lanes == 0 || storage->lane_capacity <= 0 || storage->joins == 0 || storage->join_capacity <= 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    instance->program = program;
    instance->transform = transform;
    if (host != 0) {
        instance->host = *host;
    } else {
        instance->host.user = 0;
        instance->host.eval_expr = 0;
        instance->host.set_property = 0;
        instance->host.set_child = 0;
        instance->host.transform_expr = 0;
        instance->host.contains_block = 0;
        instance->host.begin_interpolation = 0;
        instance->host.poll_interpolation = 0;
        instance->host.call_function = 0;
        instance->host.emit_event = 0;
        instance->host.rand_u32 = 0;
    }
    instance->storage = *storage;
    instance->now = 0;
    instance->shown_start = 0;
    instance->animation_start = 0;
    instance->use_animation_timebase = ATLN_FALSE;
    instance->target_id = target_id;
    atln_instance_storage_clear(&instance->storage);
    instance->storage.lanes[0].active = ATLN_TRUE;
    instance->storage.lanes[0].pc = entry_pc;
    instance->storage.lanes[0].wait_kind = ATLN_WAIT_NONE;
    return ATLN_OK;
}

ATLN_Result atln_instance_init(ATLN_Instance *instance, const ATLN_Program *program, const char *transform_name, int target_id, const ATLN_Host *host, const ATLN_InstanceStorage *storage)
{
    const ATLN_TransformInfo *transform;
    transform = atln_program_find_transform(program, transform_name);
    if (transform == 0) {
        return ATLN_ERR_NOT_FOUND;
    }
    return atln_instance_init_common(instance, program, transform, transform->entry_pc, target_id, host, storage);
}

ATLN_Result atln_instance_init_at_pc(ATLN_Instance *instance, const ATLN_Program *program, int entry_pc, int target_id, const ATLN_Host *host, const ATLN_InstanceStorage *storage)
{
    return atln_instance_init_common(instance, program, 0, entry_pc, target_id, host, storage);
}

static ATLN_Result atln_apply_prop_now(ATLN_Instance *instance, int prop_index)
{
    const ATLN_PropAssign *prop;
    ATLN_Span name;
    if (prop_index < 0 || prop_index >= instance->program->prop_count) {
        return ATLN_ERR_RUNTIME;
    }
    prop = &instance->program->props[prop_index];
    name = atln_program_symbol_name(instance->program, prop->property_symbol);
    if (instance->host.set_property != 0) {
        return instance->host.set_property(instance->host.user, instance->target_id, name, instance->program->values[prop->value_index]);
    }
    return ATLN_OK;
}

static ATLN_Result atln_apply_interp_fallback(ATLN_Instance *instance, int first_prop, int prop_count)
{
    int i;
    ATLN_Result r;
    i = 0;
    while (i < prop_count) {
        r = atln_apply_prop_now(instance, first_prop + i);
        if (r != ATLN_OK) {
            return r;
        }
        i = i + 1;
    }
    return ATLN_OK;
}

static ATLN_Result atln_execute_choice(ATLN_Instance *instance, ATLN_Lane *lane, int set_index)
{
    const ATLN_ChoiceSet *set;
    const ATLN_ChoiceEntry *entry;
    ATLN_Fixed weight;
    unsigned long total;
    unsigned long pick;
    unsigned long acc;
    int i;
    ATLN_Result r;
    if (set_index < 0 || set_index >= instance->program->choice_set_count) {
        return ATLN_ERR_RUNTIME;
    }
    set = &instance->program->choice_sets[set_index];
    total = 0UL;
    i = 0;
    while (i < set->count) {
        entry = &instance->program->choice_entries[set->first_entry + i];
        r = atln_runtime_eval_value(instance, instance->program->values[entry->weight_value_index], &weight);
        if (r != ATLN_OK) return r;
        if (weight > 0) {
            total = total + (unsigned long) weight;
        }
        i = i + 1;
    }
    if (total == 0UL) {
        lane->pc = instance->program->choice_entries[set->first_entry].target_pc;
        return ATLN_OK;
    }
    if (instance->host.rand_u32 != 0) {
        pick = instance->host.rand_u32(instance->host.user) % total;
    } else {
        pick = 0UL;
    }
    acc = 0UL;
    i = 0;
    while (i < set->count) {
        entry = &instance->program->choice_entries[set->first_entry + i];
        r = atln_runtime_eval_value(instance, instance->program->values[entry->weight_value_index], &weight);
        if (r != ATLN_OK) return r;
        if (weight > 0) {
            acc = acc + (unsigned long) weight;
            if (pick < acc) {
                lane->pc = entry->target_pc;
                return ATLN_OK;
            }
        }
        i = i + 1;
    }
    lane->pc = instance->program->choice_entries[set->first_entry].target_pc;
    return ATLN_OK;
}

static ATLN_Result atln_fork_lane(ATLN_Instance *instance, ATLN_Lane *parent, int pc, int join_id)
{
    int i;
    ATLN_Lane *lane;
    i = 0;
    while (i < instance->storage.lane_capacity) {
        lane = &instance->storage.lanes[i];
        if (lane->active == ATLN_FALSE) {
            *lane = *parent;
            lane->active = ATLN_TRUE;
            lane->finished = ATLN_FALSE;
            lane->pc = pc;
            lane->wait_kind = ATLN_WAIT_NONE;
            lane->interp_ticket = -1;
            lane->join_id = join_id;
            return ATLN_OK;
        }
        i = i + 1;
    }
    return ATLN_ERR_OVERFLOW;
}

static ATLN_Result atln_step_lane(ATLN_Instance *instance, ATLN_Lane *lane, int *budget)
{
    const ATLN_BcInstr *ins;
    ATLN_Result r;
    ATLN_Fixed value;
    ATLN_Fixed frame_start;
    ATLN_Fixed delay;
    ATLN_Bool done;
    int count;
    int ticket;
    int i;
    ATLN_Value none_value;
    while (*budget > 0 && lane->active) {
        if (lane->pc < 0 || lane->pc >= instance->program->bc.count) {
            return ATLN_ERR_RUNTIME;
        }
        ins = &instance->program->bc.code[lane->pc];
        *budget = *budget - 1;
        switch (ins->op) {
        case ATLN_OP_NOP:
            lane->pc = lane->pc + 1;
            break;
        case ATLN_OP_PUSH_FRAME:
            if (lane->frame_top >= ATLN_MAX_FRAME_DEPTH) {
                return ATLN_ERR_OVERFLOW;
            }
            lane->frames[lane->frame_top].start_time = instance->now;
            lane->frame_top = lane->frame_top + 1;
            lane->pc = lane->pc + 1;
            break;
        case ATLN_OP_POP_FRAME:
            if (lane->frame_top > 0) {
                lane->frame_top = lane->frame_top - 1;
            }
            lane->pc = lane->pc + 1;
            break;
        case ATLN_OP_RESET_FRAME:
            if (lane->frame_top > 0) {
                lane->frames[lane->frame_top - 1].start_time = instance->now;
            }
            lane->pc = lane->pc + 1;
            break;
        case ATLN_OP_SET_TIMEBASE_AT:
            instance->use_animation_timebase = ATLN_TRUE;
            lane->pc = lane->pc + 1;
            break;
        case ATLN_OP_SET_PROP:
            r = atln_apply_prop_now(instance, ins->a);
            if (r != ATLN_OK) return r;
            lane->pc = lane->pc + 1;
            break;
        case ATLN_OP_PAUSE:
            r = atln_runtime_eval_value(instance, instance->program->values[ins->a], &value);
            if (r != ATLN_OK) return r;
            if (value <= 0) {
                lane->pc = lane->pc + 1;
            } else {
                lane->wake_time = instance->now + value;
                lane->wait_kind = ATLN_WAIT_TIME;
                lane->pc = lane->pc + 1;
                return ATLN_OK;
            }
            break;
        case ATLN_OP_TIME_GATE:
            r = atln_runtime_eval_value(instance, instance->program->values[ins->a], &value);
            if (r != ATLN_OK) return r;
            frame_start = atln_lane_frame_start(instance, lane);
            if (instance->now < frame_start + value) {
                lane->wake_time = frame_start + value;
                lane->wait_kind = ATLN_WAIT_TIME;
                return ATLN_OK;
            }
            lane->pc = lane->pc + 1;
            break;
        case ATLN_OP_INTERP_BEGIN:
            ticket = -1;
            if (instance->host.begin_interpolation != 0) {
                ATLN_Span warper_name;
                warper_name = instance->program->values[ins->a].text;
                r = instance->host.begin_interpolation(instance->host.user, instance->target_id, warper_name, instance->program->values[ins->b], instance->program->props, instance->program->values, ins->c, ins->d, &ticket);
                if (r != ATLN_OK) return r;
                lane->interp_ticket = ticket;
                lane->wait_kind = ATLN_WAIT_INTERP;
                lane->pc = lane->pc + 1;
                return ATLN_OK;
            }
            r = atln_apply_interp_fallback(instance, ins->c, ins->d);
            if (r != ATLN_OK) return r;
            lane->pc = lane->pc + 1;
            break;
        case ATLN_OP_CALL_FUNCTION:
            done = ATLN_TRUE;
            delay = 0;
            if (instance->host.call_function != 0) {
                ATLN_Fixed st;
                ATLN_Fixed at;
                st = instance->now - instance->shown_start;
                at = instance->now - instance->animation_start;
                r = instance->host.call_function(instance->host.user, instance->target_id, instance->program->values[ins->a], st, at, &done, &delay);
                if (r != ATLN_OK) return r;
            }
            if (done) {
                lane->pc = lane->pc + 1;
            } else {
                lane->wake_time = instance->now + delay;
                lane->wait_kind = ATLN_WAIT_TIME;
                return ATLN_OK;
            }
            break;
        case ATLN_OP_SET_CHILD:
            none_value = atln_value_none();
            if (instance->host.set_child != 0) {
                if (ins->b >= 0) {
                    r = instance->host.set_child(instance->host.user, instance->target_id, instance->program->values[ins->a], ATLN_TRUE, instance->program->values[ins->b]);
                } else {
                    r = instance->host.set_child(instance->host.user, instance->target_id, instance->program->values[ins->a], ATLN_FALSE, none_value);
                }
                if (r != ATLN_OK) return r;
            }
            lane->pc = lane->pc + 1;
            break;
        case ATLN_OP_TRANSFORM_EXPR:
            if (instance->host.transform_expr != 0) {
                r = instance->host.transform_expr(instance->host.user, instance->target_id, instance->program->values[ins->a]);
                if (r != ATLN_OK) return r;
            }
            lane->pc = lane->pc + 1;
            break;
        case ATLN_OP_CONTAINS_BLOCK:
            if (instance->host.contains_block != 0) {
                r = instance->host.contains_block(instance->host.user, instance->target_id, instance->program, ins->a);
                if (r != ATLN_OK) return r;
            }
            lane->pc = lane->pc + 1;
            break;
        case ATLN_OP_EMIT_EVENT:
            r = atln_dispatch_symbol_event(instance, lane, ins->a);
            if (r != ATLN_OK) return r;
            if (lane->pc == ins - instance->program->bc.code) {
                lane->pc = lane->pc + 1;
            }
            break;
        case ATLN_OP_WAIT_EVENT:
            lane->wait_kind = ATLN_WAIT_EVENT;
            return ATLN_OK;
        case ATLN_OP_JUMP:
            lane->pc = ins->a;
            break;
        case ATLN_OP_REPEAT:
            if (lane->frame_top > 0) {
                lane->frames[lane->frame_top - 1].start_time = instance->now;
            }
            if (ins->b < 0) {
                lane->pc = ins->a;
            } else {
                r = atln_runtime_eval_value(instance, instance->program->values[ins->b], &value);
                if (r != ATLN_OK) return r;
                count = (int) atln_fixed_to_int(value);
                if (ins->c < 0 || ins->c >= ATLN_MAX_LOOP_SLOTS) {
                    return ATLN_ERR_RUNTIME;
                }
                lane->loop_counts[ins->c] = lane->loop_counts[ins->c] + 1;
                if (count > 1 && lane->loop_counts[ins->c] < count) {
                    lane->pc = ins->a;
                } else {
                    lane->pc = lane->pc + 1;
                }
            }
            break;
        case ATLN_OP_JOIN_INIT:
            if (ins->a < 0 || ins->a >= instance->storage.join_capacity) {
                return ATLN_ERR_OVERFLOW;
            }
            instance->storage.joins[ins->a].pending = ins->b;
            lane->pc = lane->pc + 1;
            break;
        case ATLN_OP_FORK:
            r = atln_fork_lane(instance, lane, ins->a, ins->b);
            if (r != ATLN_OK) return r;
            lane->pc = lane->pc + 1;
            break;
        case ATLN_OP_ARRIVE:
            if (ins->a >= 0 && ins->a < instance->storage.join_capacity) {
                if (instance->storage.joins[ins->a].pending > 0) {
                    instance->storage.joins[ins->a].pending = instance->storage.joins[ins->a].pending - 1;
                }
            }
            lane->pc = lane->pc + 1;
            break;
        case ATLN_OP_WAIT_JOIN:
            if (ins->a >= 0 && ins->a < instance->storage.join_capacity && instance->storage.joins[ins->a].pending <= 0) {
                lane->pc = lane->pc + 1;
            } else {
                lane->join_id = ins->a;
                lane->wait_kind = ATLN_WAIT_JOIN;
                return ATLN_OK;
            }
            break;
        case ATLN_OP_CHOICE:
            r = atln_execute_choice(instance, lane, ins->a);
            if (r != ATLN_OK) return r;
            break;
        case ATLN_OP_END_THREAD:
            lane->active = ATLN_FALSE;
            lane->finished = ATLN_TRUE;
            return ATLN_OK;
        case ATLN_OP_END:
            lane->active = ATLN_FALSE;
            lane->finished = ATLN_TRUE;
            return ATLN_OK;
        default:
            return ATLN_ERR_RUNTIME;
        }
    }
    i = 0;
    (void) i;
    return ATLN_OK;
}

ATLN_Result atln_instance_step(ATLN_Instance *instance, ATLN_Fixed dt, int instruction_budget)
{
    int i;
    int budget;
    ATLN_Result wait_result;
    ATLN_Result r;
    if (instance == 0 || instance->program == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (instruction_budget <= 0) {
        instruction_budget = 1024;
    }
    instance->now = instance->now + dt;
    budget = instruction_budget;
    i = 0;
    while (i < instance->storage.lane_capacity && budget > 0) {
        if (instance->storage.lanes[i].active) {
            wait_result = ATLN_OK;
            if (atln_lane_wait_ready(instance, &instance->storage.lanes[i], &wait_result)) {
                r = atln_step_lane(instance, &instance->storage.lanes[i], &budget);
                if (r != ATLN_OK) {
                    return r;
                }
            } else if (wait_result != ATLN_OK) {
                return wait_result;
            }
        }
        i = i + 1;
    }
    return ATLN_OK;
}

ATLN_Result atln_instance_send_event(ATLN_Instance *instance, const char *event_name)
{
    ATLN_Span name;
    int symbol;
    int i;
    ATLN_Lane *lane;
    if (instance == 0 || event_name == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    name.ptr = event_name;
    name.len = atln_cstr_len(event_name);
    symbol = atln_symtab_find(&instance->program->symtab, name);
    if (symbol < 0) {
        if (instance->host.emit_event != 0) {
            return instance->host.emit_event(instance->host.user, instance->target_id, name);
        }
        return ATLN_ERR_NOT_FOUND;
    }
    i = 0;
    while (i < instance->storage.lane_capacity) {
        lane = &instance->storage.lanes[i];
        if (lane->active && lane->wait_kind == ATLN_WAIT_EVENT) {
            return atln_dispatch_symbol_event(instance, lane, symbol);
        }
        i = i + 1;
    }
    if (instance->storage.lane_capacity > 0 && instance->storage.lanes[0].active) {
        return atln_dispatch_symbol_event(instance, &instance->storage.lanes[0], symbol);
    }
    return ATLN_OK;
}

ATLN_Bool atln_instance_is_idle(const ATLN_Instance *instance)
{
    int i;
    if (instance == 0) {
        return ATLN_TRUE;
    }
    i = 0;
    while (i < instance->storage.lane_capacity) {
        if (instance->storage.lanes[i].active) {
            return ATLN_FALSE;
        }
        i = i + 1;
    }
    return ATLN_TRUE;
}
