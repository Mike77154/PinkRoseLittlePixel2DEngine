#include "atln/atln_transition.h"

void atln_transition_args_init(ATLN_TransitionArgs *args)
{
    if (args == 0) return;
    args->old_widget = atln_value_none();
    args->new_widget = atln_value_none();
    args->delay = atln_value_none();
    args->events = atln_value_none();
    args->has_old_widget = ATLN_FALSE;
    args->has_new_widget = ATLN_FALSE;
    args->has_delay = ATLN_FALSE;
    args->has_events = ATLN_FALSE;
}

ATLN_Result atln_transition_args_from_curry(ATLN_TransitionArgs *args, const ATLN_Curry *curry)
{
    ATLN_Result r;
    if (args == 0 || curry == 0 || curry->sig == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    atln_transition_args_init(args);
    if (curry->sig->old_index >= 0) {
        r = atln_curry_get(curry, curry->sig->old_index, &args->old_widget);
        if (r == ATLN_OK) args->has_old_widget = ATLN_TRUE;
    }
    if (curry->sig->new_index >= 0) {
        r = atln_curry_get(curry, curry->sig->new_index, &args->new_widget);
        if (r == ATLN_OK) args->has_new_widget = ATLN_TRUE;
    }
    return ATLN_OK;
}

ATLN_Bool atln_transition_args_are_valid(const ATLN_TransitionArgs *args)
{
    if (args == 0) {
        return ATLN_FALSE;
    }
    if (args->has_old_widget && args->has_new_widget) {
        return ATLN_TRUE;
    }
    return ATLN_FALSE;
}

ATLN_Result atln_transition_state_init(ATLN_TransitionState *state, const ATLN_TransitionArgs *args, ATLN_Fixed duration)
{
    if (state == 0 || args == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    state->args = *args;
    state->elapsed = 0;
    state->duration = duration;
    state->done = ATLN_FALSE;
    if (duration <= 0) {
        state->done = ATLN_TRUE;
    }
    return ATLN_OK;
}

ATLN_Bool atln_transition_step(ATLN_TransitionState *state, ATLN_Fixed dt)
{
    if (state == 0) {
        return ATLN_TRUE;
    }
    if (state->done) {
        return ATLN_TRUE;
    }
    state->elapsed = state->elapsed + dt;
    if (state->elapsed >= state->duration) {
        state->elapsed = state->duration;
        state->done = ATLN_TRUE;
    }
    return state->done;
}
