#ifndef PBB2D_EVENTS_H
#define PBB2D_EVENTS_H

#include "pbb2d_fixed.h"

enum PBB2D_EventType {
    PBB2D_EVENT_NONE = 0,
    PBB2D_EVENT_SPAWN,
    PBB2D_EVENT_UPDATE,
    PBB2D_EVENT_WORLD_HIT,
    PBB2D_EVENT_OBJECT_HIT,
    PBB2D_EVENT_EXPIRE,
    PBB2D_EVENT_RELEASE,
    PBB2D_EVENT_SPLIT,
    PBB2D_EVENT_BOUNCE,
    PBB2D_EVENT_PIERCE,
    PBB2D_EVENT_EXPLODE,
    PBB2D_EVENT_TRANSFORM,
    PBB2D_EVENT_CUSTOM
};

enum PBB2D_EventSeverity {
    PBB2D_EVENT_SEVERITY_NONE = 0,
    PBB2D_EVENT_SEVERITY_DEBUG = 1,
    PBB2D_EVENT_SEVERITY_INFO = 2,
    PBB2D_EVENT_SEVERITY_IMPORTANT = 3,
    PBB2D_EVENT_SEVERITY_CRITICAL = 4
};

typedef struct PBB2D_Event {
    int type;
    int severity;
    int projectile_id;
    int projectile_type;
    int owner_id;
    int target_id;
    int reason;
    int hit_kind;
    int response;
    int data_i0;
    int data_i1;
    int tag_mask;
    pbb2d_fp x;
    pbb2d_fp y;
    pbb2d_fp normal_x;
    pbb2d_fp normal_y;
} PBB2D_Event;

const char *pbb2d_event_name(int event_type);
const char *pbb2d_event_severity_name(int severity);
int pbb2d_event_default_severity(int event_type);

#endif
