#ifndef GK89_PROBE_H
#define GK89_PROBE_H

#include "gk89_core.h"

typedef struct gk89_probe {
    int hit;
    int hit_id;
    int target;
    int count;
    int on_floor;
    int under_ceiling;
    int by_wall;
    int by_wall_left;
    int by_wall_right;
    int touching_solid;
    int touching_jumpthru;
    int touching_slope;
    gk89_fix x;
    gk89_fix y;
    gk89_fix nx;
    gk89_fix ny;
} gk89_probe;

#ifdef __cplusplus
extern "C" {
#endif

void gk89_probe_clear(gk89_probe *p);
int gk89_probe_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int target, gk89_probe *out_probe);
int gk89_probe_offset(gk89_world *w, int self_id, gk89_fix ox, gk89_fix oy, int target, gk89_probe *out_probe);
int gk89_probe_motion(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy, int target, gk89_probe *out_probe);
int gk89_probe_line(gk89_world *w, int self_id, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int target, gk89_probe *out_probe);
int gk89_probe_rect(gk89_world *w, int self_id, gk89_rect rect, int target, gk89_probe *out_probe);
int gk89_probe_circle(gk89_world *w, int self_id, gk89_fix cx, gk89_fix cy, gk89_fix radius, int target, gk89_probe *out_probe);

void gk89_contact_copy(gk89_world *w, int self_id, gk89_contact_state *out_contact);
int gk89_contact_floor_id(gk89_world *w, int self_id);
int gk89_contact_ceiling_id(gk89_world *w, int self_id);
int gk89_contact_wall_left_id(gk89_world *w, int self_id);
int gk89_contact_wall_right_id(gk89_world *w, int self_id);
int gk89_contact_last_hit_id(gk89_world *w, int self_id);

#ifdef __cplusplus
}
#endif

#endif
