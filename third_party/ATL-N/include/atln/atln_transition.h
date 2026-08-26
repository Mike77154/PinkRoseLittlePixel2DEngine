#ifndef ATLN_TRANSITION_H
#define ATLN_TRANSITION_H

#include "atln_params.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_TransitionArgs {
    ATLN_Value old_widget;
    ATLN_Value new_widget;
    ATLN_Value delay;
    ATLN_Value events;
    ATLN_Bool has_old_widget;
    ATLN_Bool has_new_widget;
    ATLN_Bool has_delay;
    ATLN_Bool has_events;
} ATLN_TransitionArgs;

typedef struct ATLN_TransitionState {
    ATLN_TransitionArgs args;
    ATLN_Fixed elapsed;
    ATLN_Fixed duration;
    ATLN_Bool done;
} ATLN_TransitionState;

void atln_transition_args_init(ATLN_TransitionArgs *args);
ATLN_Result atln_transition_args_from_curry(ATLN_TransitionArgs *args, const ATLN_Curry *curry);
ATLN_Result atln_transition_state_init(ATLN_TransitionState *state, const ATLN_TransitionArgs *args, ATLN_Fixed duration);
ATLN_Bool atln_transition_args_are_valid(const ATLN_TransitionArgs *args);
ATLN_Bool atln_transition_step(ATLN_TransitionState *state, ATLN_Fixed dt);

#ifdef __cplusplus
}
#endif

#endif
