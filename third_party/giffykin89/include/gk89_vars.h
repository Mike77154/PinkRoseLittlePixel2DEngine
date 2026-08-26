#ifndef GK89_VARS_H
#define GK89_VARS_H

#include "gk89_core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* GameMaker-like instance variables, expressed as explicit C functions. */
gk89_fix gk89_x(gk89_world *w, int id);
gk89_fix gk89_y(gk89_world *w, int id);
gk89_fix gk89_xprevious(gk89_world *w, int id);
gk89_fix gk89_yprevious(gk89_world *w, int id);
gk89_fix gk89_xstart(gk89_world *w, int id);
gk89_fix gk89_ystart(gk89_world *w, int id);
gk89_fix gk89_width(gk89_world *w, int id);
gk89_fix gk89_height(gk89_world *w, int id);
gk89_fix gk89_bbox_left(gk89_world *w, int id);
gk89_fix gk89_bbox_top(gk89_world *w, int id);
gk89_fix gk89_bbox_right(gk89_world *w, int id);
gk89_fix gk89_bbox_bottom(gk89_world *w, int id);

gk89_fix gk89_hspeed(gk89_world *w, int id);
gk89_fix gk89_vspeed(gk89_world *w, int id);
gk89_fix gk89_speed(gk89_world *w, int id);
int gk89_direction(gk89_world *w, int id);
gk89_fix gk89_gravity(gk89_world *w, int id);
int gk89_gravity_direction(gk89_world *w, int id);
gk89_fix gk89_friction(gk89_world *w, int id);
int gk89_solid(gk89_world *w, int id);
int gk89_enabled(gk89_world *w, int id);

void gk89_x_set(gk89_world *w, int id, gk89_fix v);
void gk89_y_set(gk89_world *w, int id, gk89_fix v);
void gk89_xy_set(gk89_world *w, int id, gk89_fix x, gk89_fix y);
void gk89_size_set(gk89_world *w, int id, gk89_fix width, gk89_fix height);
void gk89_hspeed_set(gk89_world *w, int id, gk89_fix v);
void gk89_vspeed_set(gk89_world *w, int id, gk89_fix v);
void gk89_speed_set(gk89_world *w, int id, gk89_fix v);
void gk89_speed_add(gk89_world *w, int id, gk89_fix v);
void gk89_direction_set(gk89_world *w, int id, int dir);
void gk89_gravity_set(gk89_world *w, int id, gk89_fix v);
void gk89_gravity_direction_set(gk89_world *w, int id, int dir);
void gk89_friction_set(gk89_world *w, int id, gk89_fix v);
void gk89_solid_set(gk89_world *w, int id, int enabled);
void gk89_enabled_set(gk89_world *w, int id, int enabled);
void gk89_family_set(gk89_world *w, int id, int family);
void gk89_layer_set(gk89_world *w, int id, int layer);
int gk89_family(gk89_world *w, int id);
int gk89_layer(gk89_world *w, int id);

/* Friendly GM-ish wrappers for people browsing symbols. */
#define gk_gm_x(w,id) gk89_x((w),(id))
#define gk_gm_y(w,id) gk89_y((w),(id))
#define gk_gm_xprevious(w,id) gk89_xprevious((w),(id))
#define gk_gm_yprevious(w,id) gk89_yprevious((w),(id))
#define gk_gm_xstart(w,id) gk89_xstart((w),(id))
#define gk_gm_ystart(w,id) gk89_ystart((w),(id))
#define gk_gm_hspeed(w,id) gk89_hspeed((w),(id))
#define gk_gm_vspeed(w,id) gk89_vspeed((w),(id))
#define gk_gm_speed(w,id) gk89_speed((w),(id))
#define gk_gm_direction(w,id) gk89_direction((w),(id))
#define gk_gm_gravity(w,id) gk89_gravity((w),(id))
#define gk_gm_gravity_direction(w,id) gk89_gravity_direction((w),(id))
#define gk_gm_friction(w,id) gk89_friction((w),(id))
#define gk_gm_solid(w,id) gk89_solid((w),(id))

#ifdef __cplusplus
}
#endif

#endif
