#include "atln/atln_predict.h"

void atln_predict_stats_clear(ATLN_PredictStats *stats)
{
    if (stats == 0) return;
    stats->value_count = 0;
    stats->expr_count = 0;
    stats->child_count = 0;
    stats->property_count = 0;
    stats->function_count = 0;
    stats->contains_count = 0;
    stats->transform_count = 0;
}

static ATLN_Result atln_predict_call_value(const ATLN_PredictCallbacks *callbacks, ATLN_Value v, ATLN_PredictStats *stats)
{
    ATLN_Result r;
    if (stats != 0) stats->value_count = stats->value_count + 1;
    if (callbacks != 0 && callbacks->value != 0) {
        r = callbacks->value(callbacks->user, v);
        if (r != ATLN_OK) return r;
    }
    if ((v.kind == ATLN_VALUE_EXPR || v.kind == ATLN_VALUE_SYMBOL || v.kind == ATLN_VALUE_RAW) && callbacks != 0 && callbacks->expr != 0) {
        if (stats != 0) stats->expr_count = stats->expr_count + 1;
        r = callbacks->expr(callbacks->user, v);
        if (r != ATLN_OK) return r;
    }
    return ATLN_OK;
}

ATLN_Result atln_predict_program(const ATLN_Program *program, const ATLN_PredictCallbacks *callbacks, ATLN_PredictStats *stats)
{
    int i;
    ATLN_Result r;
    if (program == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (stats != 0) atln_predict_stats_clear(stats);
    i = 0;
    while (i < program->value_count) {
        r = atln_predict_call_value(callbacks, program->values[i], stats);
        if (r != ATLN_OK) return r;
        i = i + 1;
    }
    return ATLN_OK;
}

static ATLN_Result atln_predict_prop(const ATLN_Program *program, const ATLN_PredictCallbacks *callbacks, ATLN_PredictStats *stats, int prop_index)
{
    const ATLN_PropAssign *p;
    ATLN_Span name;
    ATLN_Result r;
    int i;
    if (prop_index < 0 || prop_index >= program->prop_count) {
        return ATLN_ERR_RUNTIME;
    }
    p = &program->props[prop_index];
    name = atln_program_symbol_name(program, p->property_symbol);
    if (callbacks != 0 && callbacks->property != 0) {
        r = callbacks->property(callbacks->user, name, program->values[p->value_index]);
        if (r != ATLN_OK) return r;
    }
    if (stats != 0) stats->property_count = stats->property_count + 1;
    r = atln_predict_call_value(callbacks, program->values[p->value_index], stats);
    if (r != ATLN_OK) return r;
    i = 0;
    while (i < p->knot_count) {
        r = atln_predict_call_value(callbacks, program->values[p->first_knot_value + i], stats);
        if (r != ATLN_OK) return r;
        i = i + 1;
    }
    if (p->circles_value_index >= 0) {
        r = atln_predict_call_value(callbacks, program->values[p->circles_value_index], stats);
        if (r != ATLN_OK) return r;
    }
    return ATLN_OK;
}

ATLN_Result atln_predict_transform(const ATLN_Program *program, const ATLN_TransformInfo *transform, const ATLN_PredictCallbacks *callbacks, ATLN_PredictStats *stats, int budget)
{
    int pc;
    int used;
    const ATLN_BcInstr *ins;
    ATLN_Result r;
    if (program == 0 || transform == 0 || budget <= 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (stats != 0) atln_predict_stats_clear(stats);
    pc = transform->entry_pc;
    used = 0;
    while (pc >= 0 && pc < program->bc.count && used < budget) {
        ins = &program->bc.code[pc];
        if (ins->op == ATLN_OP_SET_PROP) {
            r = atln_predict_prop(program, callbacks, stats, ins->a);
            if (r != ATLN_OK) return r;
        } else if (ins->op == ATLN_OP_INTERP_BEGIN) {
            int i;
            i = 0;
            while (i < ins->c) {
                r = atln_predict_prop(program, callbacks, stats, ins->b + i);
                if (r != ATLN_OK) return r;
                i = i + 1;
            }
            r = atln_predict_call_value(callbacks, program->values[ins->a], stats);
            if (r != ATLN_OK) return r;
        } else if (ins->op == ATLN_OP_SET_CHILD) {
            if (callbacks != 0 && callbacks->child != 0) {
                r = callbacks->child(callbacks->user, program->values[ins->a]);
                if (r != ATLN_OK) return r;
            }
            if (stats != 0) stats->child_count = stats->child_count + 1;
            r = atln_predict_call_value(callbacks, program->values[ins->a], stats);
            if (r != ATLN_OK) return r;
        } else if (ins->op == ATLN_OP_CALL_FUNCTION) {
            if (callbacks != 0 && callbacks->function_call != 0) {
                r = callbacks->function_call(callbacks->user, program->values[ins->a]);
                if (r != ATLN_OK) return r;
            }
            if (stats != 0) stats->function_count = stats->function_count + 1;
            r = atln_predict_call_value(callbacks, program->values[ins->a], stats);
            if (r != ATLN_OK) return r;
        } else if (ins->op == ATLN_OP_CONTAINS_BLOCK) {
            if (callbacks != 0 && callbacks->contains_entry != 0) {
                r = callbacks->contains_entry(callbacks->user, ins->a);
                if (r != ATLN_OK) return r;
            }
            if (stats != 0) stats->contains_count = stats->contains_count + 1;
        } else if (ins->op == ATLN_OP_TRANSFORM_EXPR) {
            if (callbacks != 0 && callbacks->transform_ref != 0) {
                r = callbacks->transform_ref(callbacks->user, program->values[ins->a]);
                if (r != ATLN_OK) return r;
            }
            if (stats != 0) stats->transform_count = stats->transform_count + 1;
            r = atln_predict_call_value(callbacks, program->values[ins->a], stats);
            if (r != ATLN_OK) return r;
        } else if (ins->op == ATLN_OP_END || ins->op == ATLN_OP_END_THREAD) {
            return ATLN_OK;
        }
        pc = pc + 1;
        used = used + 1;
    }
    return ATLN_OK;
}
