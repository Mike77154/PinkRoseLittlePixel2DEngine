#ifndef GK89_GAMEMAKER_H
#define GK89_GAMEMAKER_H

#include "gk89_core.h"

#ifdef __cplusplus
extern "C" {
#endif

int gk_gm_place_meeting(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int obj);
int gk_gm_place_empty(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int obj_optional);
int gk_gm_place_free(gk89_world *w, int self_id, gk89_fix x, gk89_fix y);
int gk_gm_position_meeting(gk89_world *w, gk89_fix x, gk89_fix y, int obj);
int gk_gm_position_empty(gk89_world *w, gk89_fix x, gk89_fix y, int obj_optional);
int gk_gm_position_change(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int obj, int perform_events);
int gk_gm_position_destroy(gk89_world *w, gk89_fix x, gk89_fix y, int obj);
int gk_gm_instance_place(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int obj);
int gk_gm_instance_place_list(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int obj, gk89_result_list *list, int ordered);
int gk_gm_instance_position(gk89_world *w, gk89_fix x, gk89_fix y, int obj);
int gk_gm_instance_position_list(gk89_world *w, gk89_fix x, gk89_fix y, int obj, gk89_result_list *list, int ordered);

int gk_gm_collision_point(gk89_world *w, gk89_fix x, gk89_fix y, int obj, int prec, int notme, int self_id);
int gk_gm_collision_point_list(gk89_world *w, gk89_fix x, gk89_fix y, int obj, int prec, int notme, int self_id, gk89_result_list *list, int ordered);
int gk_gm_collision_rectangle(gk89_world *w, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int obj, int prec, int notme, int self_id);
int gk_gm_collision_rectangle_list(gk89_world *w, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int obj, int prec, int notme, int self_id, gk89_result_list *list, int ordered);
int gk_gm_collision_circle(gk89_world *w, gk89_fix xc, gk89_fix yc, gk89_fix radius, int obj, int prec, int notme, int self_id);
int gk_gm_collision_circle_list(gk89_world *w, gk89_fix xc, gk89_fix yc, gk89_fix radius, int obj, int prec, int notme, int self_id, gk89_result_list *list, int ordered);
int gk_gm_collision_ellipse(gk89_world *w, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int obj, int prec, int notme, int self_id);
int gk_gm_collision_ellipse_list(gk89_world *w, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int obj, int prec, int notme, int self_id, gk89_result_list *list, int ordered);
int gk_gm_collision_line(gk89_world *w, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int obj, int prec, int notme, int self_id);
int gk_gm_collision_line_list(gk89_world *w, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int obj, int prec, int notme, int self_id, gk89_result_list *list, int ordered);

int gk_gm_point_in_rectangle(gk89_fix px, gk89_fix py, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2);
int gk_gm_point_in_triangle(gk89_fix px, gk89_fix py, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, gk89_fix x3, gk89_fix y3);
int gk_gm_point_in_circle(gk89_fix px, gk89_fix py, gk89_fix cx, gk89_fix cy, gk89_fix radius);
int gk_gm_rectangle_in_rectangle(gk89_fix sx1, gk89_fix sy1, gk89_fix sx2, gk89_fix sy2, gk89_fix dx1, gk89_fix dy1, gk89_fix dx2, gk89_fix dy2);
int gk_gm_rectangle_in_triangle(gk89_fix sx1, gk89_fix sy1, gk89_fix sx2, gk89_fix sy2, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, gk89_fix x3, gk89_fix y3);
int gk_gm_rectangle_in_circle(gk89_fix sx1, gk89_fix sy1, gk89_fix sx2, gk89_fix sy2, gk89_fix cx, gk89_fix cy, gk89_fix radius);

void gk_gm_motion_set(gk89_world *w, int self_id, int dir, gk89_fix speed);
void gk_gm_motion_add(gk89_world *w, int self_id, int dir, gk89_fix speed);
void gk_gm_move_towards_point(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, gk89_fix speed);
void gk_gm_move_bounce_all(gk89_world *w, int self_id, int advanced);
void gk_gm_move_bounce_solid(gk89_world *w, int self_id, int advanced);
void gk_gm_move_contact_all(gk89_world *w, int self_id, int dir, int maxdist);
void gk_gm_move_contact_solid(gk89_world *w, int self_id, int dir, int maxdist);
void gk_gm_move_outside_all(gk89_world *w, int self_id, int dir, int maxdist);
void gk_gm_move_outside_solid(gk89_world *w, int self_id, int dir, int maxdist);
void gk_gm_move_random(gk89_world *w, int self_id, gk89_fix hsnap, gk89_fix vsnap, int cells_x, int cells_y);
void gk_gm_move_snap(gk89_world *w, int self_id, gk89_fix hsnap, gk89_fix vsnap);
void gk_gm_move_wrap(gk89_world *w, int self_id, int hor, int vert, gk89_fix margin, gk89_rect bounds);
int gk_gm_place_snapped(gk89_world *w, int self_id, gk89_fix hsnap, gk89_fix vsnap);
void gk_gm_move_and_collide(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy, int obj);

#ifdef GK89_ENABLE_GM_SHORT_NAMES
#define place_meeting gk_gm_place_meeting
#define place_empty gk_gm_place_empty
#define place_free gk_gm_place_free
#define position_meeting gk_gm_position_meeting
#define position_empty gk_gm_position_empty
#define instance_place gk_gm_instance_place
#define instance_place_list gk_gm_instance_place_list
#define instance_position gk_gm_instance_position
#define instance_position_list gk_gm_instance_position_list
#define collision_point gk_gm_collision_point
#define collision_point_list gk_gm_collision_point_list
#define collision_rectangle gk_gm_collision_rectangle
#define collision_rectangle_list gk_gm_collision_rectangle_list
#define collision_circle gk_gm_collision_circle
#define collision_circle_list gk_gm_collision_circle_list
#define collision_ellipse gk_gm_collision_ellipse
#define collision_ellipse_list gk_gm_collision_ellipse_list
#define collision_line gk_gm_collision_line
#define collision_line_list gk_gm_collision_line_list
#define point_in_rectangle gk_gm_point_in_rectangle
#define point_in_triangle gk_gm_point_in_triangle
#define point_in_circle gk_gm_point_in_circle
#define rectangle_in_rectangle gk_gm_rectangle_in_rectangle
#define rectangle_in_triangle gk_gm_rectangle_in_triangle
#define rectangle_in_circle gk_gm_rectangle_in_circle
#define motion_set gk_gm_motion_set
#define motion_add gk_gm_motion_add
#define move_towards_point gk_gm_move_towards_point
#define move_bounce_all gk_gm_move_bounce_all
#define move_bounce_solid gk_gm_move_bounce_solid
#define move_contact_all gk_gm_move_contact_all
#define move_contact_solid gk_gm_move_contact_solid
#define move_outside_all gk_gm_move_outside_all
#define move_outside_solid gk_gm_move_outside_solid
#define move_random gk_gm_move_random
#define move_snap gk_gm_move_snap
#define move_wrap gk_gm_move_wrap
#define place_snapped gk_gm_place_snapped
#define move_and_collide gk_gm_move_and_collide
#endif

#ifdef __cplusplus
}
#endif

#endif
