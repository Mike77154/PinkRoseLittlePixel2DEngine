#ifndef ATLN_RUNTIME_H
#define ATLN_RUNTIME_H

#include "atln_transpiler.h"

#ifdef __cplusplus
extern "C" {
#endif

struct ATLN_Instance;

typedef struct ATLN_Host {
    void *user;
    ATLN_Result (*eval_expr)(void *user, ATLN_Value value, ATLN_Fixed *out_value);
    ATLN_Result (*set_property)(void *user, int target_id, ATLN_Span property_name, ATLN_Value value);
    ATLN_Result (*set_child)(void *user, int target_id, ATLN_Value child, ATLN_Bool has_transition, ATLN_Value transition);
    ATLN_Result (*transform_expr)(void *user, int target_id, ATLN_Value transform_expr);
    ATLN_Result (*contains_block)(void *user, int target_id, const ATLN_Program *program, int entry_pc);
    ATLN_Result (*begin_interpolation)(void *user, int target_id, ATLN_Span warper_name, ATLN_Value duration, const ATLN_PropAssign *props, const ATLN_Value *values, int first_prop, int prop_count, int *out_ticket);
    ATLN_Result (*poll_interpolation)(void *user, int ticket, ATLN_Bool *out_done);
    ATLN_Result (*call_function)(void *user, int target_id, ATLN_Value function_name, ATLN_Fixed shown_time, ATLN_Fixed animation_time, ATLN_Bool *out_done, ATLN_Fixed *out_delay);
    ATLN_Result (*emit_event)(void *user, int target_id, ATLN_Span event_name);
    unsigned long (*rand_u32)(void *user);
} ATLN_Host;

typedef enum ATLN_LaneWaitKind {
    ATLN_WAIT_NONE = 0,
    ATLN_WAIT_TIME,
    ATLN_WAIT_INTERP,
    ATLN_WAIT_JOIN,
    ATLN_WAIT_EVENT
} ATLN_LaneWaitKind;

typedef struct ATLN_LaneFrame {
    ATLN_Fixed start_time;
} ATLN_LaneFrame;

typedef struct ATLN_Lane {
    ATLN_Bool active;
    ATLN_Bool finished;
    int pc;
    ATLN_LaneWaitKind wait_kind;
    ATLN_Fixed wake_time;
    int interp_ticket;
    int join_id;
    int loop_counts[ATLN_MAX_LOOP_SLOTS];
    ATLN_LaneFrame frames[ATLN_MAX_FRAME_DEPTH];
    int frame_top;
} ATLN_Lane;

typedef struct ATLN_JoinSlot {
    int pending;
} ATLN_JoinSlot;

typedef struct ATLN_InstanceStorage {
    ATLN_Lane *lanes;
    int lane_capacity;
    ATLN_JoinSlot *joins;
    int join_capacity;
} ATLN_InstanceStorage;

typedef struct ATLN_Instance {
    const ATLN_Program *program;
    const ATLN_TransformInfo *transform;
    ATLN_Host host;
    ATLN_InstanceStorage storage;
    ATLN_Fixed now;
    ATLN_Fixed shown_start;
    ATLN_Fixed animation_start;
    ATLN_Bool use_animation_timebase;
    int target_id;
} ATLN_Instance;

void atln_instance_storage_clear(ATLN_InstanceStorage *storage);
ATLN_Result atln_instance_init(ATLN_Instance *instance, const ATLN_Program *program, const char *transform_name, int target_id, const ATLN_Host *host, const ATLN_InstanceStorage *storage);
ATLN_Result atln_instance_init_at_pc(ATLN_Instance *instance, const ATLN_Program *program, int entry_pc, int target_id, const ATLN_Host *host, const ATLN_InstanceStorage *storage);
ATLN_Result atln_instance_step(ATLN_Instance *instance, ATLN_Fixed dt, int instruction_budget);
ATLN_Result atln_instance_send_event(ATLN_Instance *instance, const char *event_name);
ATLN_Bool atln_instance_is_idle(const ATLN_Instance *instance);

#ifdef __cplusplus
}
#endif

#endif
