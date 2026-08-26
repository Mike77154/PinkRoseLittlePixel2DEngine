#ifndef GK89_OUTPUT_H
#define GK89_OUTPUT_H

#include "gk89_fixed.h"

#define GK89_EVENT_NONE 0
#define GK89_EVENT_COLLISION 1
#define GK89_EVENT_OVERLAP 2
#define GK89_EVENT_LAND 3
#define GK89_EVENT_JUMP 4
#define GK89_EVENT_FALL 5
#define GK89_EVENT_MOVE 6
#define GK89_EVENT_STOP 7
#define GK89_EVENT_STEP 8
#define GK89_EVENT_HSTEP 9
#define GK89_EVENT_VSTEP 10
#define GK89_EVENT_HIT_WALL 11
#define GK89_EVENT_HIT_CEILING 12
#define GK89_EVENT_LEFT_FLOOR 13
#define GK89_EVENT_PUSHOUT 14
#define GK89_EVENT_BOUNCE 15
#define GK89_EVENT_BLOCKED 16

struct gk89_event {
    int type;
    int self_id;
    int other_id;
    gk89_fix x;
    gk89_fix y;
    gk89_fix nx;
    gk89_fix ny;
};

typedef struct gk89_event gk89_event;

typedef struct gk89_output {
    gk89_event events[GK89_MAX_EVENTS];
    int head;
    int count;
    int overflowed;
} gk89_output;

#ifdef __cplusplus
extern "C" {
#endif

void gk89_out_init(gk89_output *out);
void gk89_out_clear(gk89_output *out);
int gk89_out_emit(gk89_output *out, int type, int self_id, int other_id,
                  gk89_fix x, gk89_fix y, gk89_fix nx, gk89_fix ny);
int gk89_out_poll(gk89_output *out, gk89_event *ev);
int gk89_out_peek(const gk89_output *out, int index, gk89_event *ev);
int gk89_out_seen(const gk89_output *out, int self_id, int type);
int gk89_out_seen_with_other(const gk89_output *out, int self_id, int other_id, int type);
int gk89_out_count(const gk89_output *out);
int gk89_out_overflowed(const gk89_output *out);

#ifdef __cplusplus
}
#endif

#endif
