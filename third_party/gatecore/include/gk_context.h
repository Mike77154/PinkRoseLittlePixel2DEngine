#ifndef GK_CONTEXT_H
#define GK_CONTEXT_H

#include "gk_host.h"

typedef struct GK_QueuedEvent
{
    char name[GK_MAX_NAME];
    char gate_name[GK_MAX_NAME];
    int used;
} GK_QueuedEvent;

struct GK_Context
{
    GK_Gate gates[GK_MAX_GATES];
    int gate_count;
    GK_Store store;
    GK_Host host;
    GK_QueuedEvent events[GK_MAX_EVENT_QUEUE];
    int event_count;
    char current_room[GK_MAX_NAME];
    char pending_room[GK_MAX_NAME];
    char last_message[GK_MAX_TEXT];
    char last_sound[GK_MAX_NAME];
    char last_anim[GK_MAX_NAME];
    int blocked;
    int passed;
    int halted;
};

void       gk_context_init(GK_Context *ctx);
void       gk_context_set_host(GK_Context *ctx, const GK_Host *host);
GK_Gate   *gk_context_add_gate(GK_Context *ctx, const char *name);
GK_Gate   *gk_context_find_gate(GK_Context *ctx, const char *name);
const GK_Gate *gk_context_find_gate_const(const GK_Context *ctx, const char *name);
int        gk_context_queue_event(GK_Context *ctx, const char *event_name, const char *gate_name);
int        gk_context_eval_gate(GK_Context *ctx, const char *gate_name, GK_GateResult *out_result, GK_Error *error);
int        gk_context_commit_pending_room(GK_Context *ctx);

#endif
