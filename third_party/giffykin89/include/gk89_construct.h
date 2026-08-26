#ifndef GK89_CONSTRUCT_H
#define GK89_CONSTRUCT_H

#include "gk89_core.h"
#include "gk89_input.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Common conditions */
int gk_c3_is_overlapping(gk89_world *w, int self_id, int obj);
int gk_c3_is_overlapping_at_offset(gk89_world *w, int self_id, gk89_fix ox, gk89_fix oy, int obj);
int gk_c3_on_collision(gk89_world *w, int self_id, int obj);

/* Solid behavior */
int gk_c3_solid_is_enabled(gk89_world *w, int id);
void gk_c3_solid_set_enabled(gk89_world *w, int id, int enabled);
void gk_c3_solid_set_tags(gk89_world *w, int id, gk89_u32 tags);
gk89_u32 gk_c3_solid_tags(gk89_world *w, int id);

/* Jump-thru behavior */
int gk_c3_jumpthru_is_enabled(gk89_world *w, int id);
void gk_c3_jumpthru_set_enabled(gk89_world *w, int id, int enabled);

/* Platform behavior conditions */
int gk_c3_platform_compare_speed(gk89_world *w, int id, int op, gk89_fix value);
int gk_c3_platform_is_by_wall(gk89_world *w, int id, int side);
int gk_c3_platform_is_double_jump_enabled(gk89_world *w, int id);
int gk_c3_platform_is_enabled(gk89_world *w, int id);
int gk_c3_platform_is_falling(gk89_world *w, int id);
int gk_c3_platform_is_jumping(gk89_world *w, int id);
int gk_c3_platform_is_moving(gk89_world *w, int id);
int gk_c3_platform_is_on_floor(gk89_world *w, int id);
int gk_c3_platform_on_fall(gk89_world *w, int id);
int gk_c3_platform_on_jump(gk89_world *w, int id);
int gk_c3_platform_on_landed(gk89_world *w, int id);
int gk_c3_platform_on_moved(gk89_world *w, int id);
int gk_c3_platform_on_stopped(gk89_world *w, int id);

/* Platform behavior actions */
void gk_c3_platform_fall_through(gk89_world *w, int id);
void gk_c3_platform_reset_double_jump(gk89_world *w, int id);
void gk_c3_platform_set_acceleration(gk89_world *w, int id, gk89_fix v);
void gk_c3_platform_set_deceleration(gk89_world *w, int id, gk89_fix v);
void gk_c3_platform_set_default_controls(gk89_world *w, int id, int enabled);
void gk_c3_platform_set_double_jump(gk89_world *w, int id, int enabled);
void gk_c3_platform_set_gravity(gk89_world *w, int id, gk89_fix v);
void gk_c3_platform_set_jump_strength(gk89_world *w, int id, gk89_fix v);
void gk_c3_platform_set_jump_sustain(gk89_world *w, int id, gk89_fix v);
void gk_c3_platform_set_max_fall_speed(gk89_world *w, int id, gk89_fix v);
void gk_c3_platform_set_max_speed(gk89_world *w, int id, gk89_fix v);
void gk_c3_platform_set_enabled(gk89_world *w, int id, int enabled);
void gk_c3_platform_set_vector_x(gk89_world *w, int id, gk89_fix v);
void gk_c3_platform_set_vector_y(gk89_world *w, int id, gk89_fix v);
void gk_c3_platform_simulate_control(gk89_world *w, int id, int control);

/* Platform behavior expressions */
gk89_fix gk_c3_platform_acceleration(gk89_world *w, int id);
gk89_fix gk_c3_platform_deceleration(gk89_world *w, int id);
gk89_fix gk_c3_platform_gravity(gk89_world *w, int id);
gk89_fix gk_c3_platform_jump_strength(gk89_world *w, int id);
gk89_fix gk_c3_platform_jump_sustain(gk89_world *w, int id);
gk89_fix gk_c3_platform_max_fall_speed(gk89_world *w, int id);
gk89_fix gk_c3_platform_max_speed(gk89_world *w, int id);
int gk_c3_platform_moving_angle(gk89_world *w, int id);
gk89_fix gk_c3_platform_speed(gk89_world *w, int id);
gk89_fix gk_c3_platform_vector_x(gk89_world *w, int id);
gk89_fix gk_c3_platform_vector_y(gk89_world *w, int id);

/* Bullet behavior */
int gk_c3_bullet_compare_speed(gk89_world *w, int id, int op, gk89_fix value);
int gk_c3_bullet_compare_distance_travelled(gk89_world *w, int id, int op, gk89_fix value);
int gk_c3_bullet_is_enabled(gk89_world *w, int id);
int gk_c3_bullet_on_step(gk89_world *w, int id);
void gk_c3_bullet_bounce_off_object(gk89_world *w, int id, int obj);
void gk_c3_bullet_set_acceleration(gk89_world *w, int id, gk89_fix v);
void gk_c3_bullet_set_bounce_off_solids(gk89_world *w, int id, int enabled);
void gk_c3_bullet_set_angle_of_motion(gk89_world *w, int id, int angle);
void gk_c3_bullet_set_distance_travelled(gk89_world *w, int id, gk89_fix v);
void gk_c3_bullet_set_enabled(gk89_world *w, int id, int enabled);
void gk_c3_bullet_set_gravity(gk89_world *w, int id, gk89_fix v);
void gk_c3_bullet_set_speed(gk89_world *w, int id, gk89_fix v);
void gk_c3_bullet_set_vector(gk89_world *w, int id, gk89_fix vx, gk89_fix vy);
void gk_c3_bullet_stop_stepping(gk89_world *w, int id);
gk89_fix gk_c3_bullet_acceleration(gk89_world *w, int id);
int gk_c3_bullet_angle_of_motion(gk89_world *w, int id);
gk89_fix gk_c3_bullet_distance_travelled(gk89_world *w, int id);
gk89_fix gk_c3_bullet_gravity(gk89_world *w, int id);
gk89_fix gk_c3_bullet_speed(gk89_world *w, int id);
gk89_fix gk_c3_bullet_vector_x(gk89_world *w, int id);
gk89_fix gk_c3_bullet_vector_y(gk89_world *w, int id);

/* Custom Movement behavior */
int gk_c3_custom_compare_speed(gk89_world *w, int id, int op, gk89_fix value);
int gk_c3_custom_is_enabled(gk89_world *w, int id);
int gk_c3_custom_is_moving(gk89_world *w, int id);
int gk_c3_custom_on_horizontal_step(gk89_world *w, int id);
int gk_c3_custom_on_vertical_step(gk89_world *w, int id);
int gk_c3_custom_on_step(gk89_world *w, int id);
void gk_c3_custom_set_enabled(gk89_world *w, int id, int enabled);
void gk_c3_custom_rotate_clockwise(gk89_world *w, int id, int degrees);
void gk_c3_custom_rotate_counterclockwise(gk89_world *w, int id, int degrees);
void gk_c3_custom_set_angle_of_motion(gk89_world *w, int id, int angle);
void gk_c3_custom_accelerate(gk89_world *w, int id, gk89_fix amount);
void gk_c3_custom_accelerate_toward_angle(gk89_world *w, int id, int angle, gk89_fix amount);
void gk_c3_custom_accelerate_toward_position(gk89_world *w, int id, gk89_fix x, gk89_fix y, gk89_fix amount);
void gk_c3_custom_push_out_solid(gk89_world *w, int id, int mode);
void gk_c3_custom_push_out_solid_at_angle(gk89_world *w, int id, int angle);
void gk_c3_custom_reverse(gk89_world *w, int id);
void gk_c3_custom_set_speed(gk89_world *w, int id, gk89_fix v);
void gk_c3_custom_stop(gk89_world *w, int id);
void gk_c3_custom_stop_stepping(gk89_world *w, int id);
gk89_fix gk_c3_custom_dx(gk89_world *w, int id);
gk89_fix gk_c3_custom_dy(gk89_world *w, int id);
int gk_c3_custom_moving_angle(gk89_world *w, int id);
gk89_fix gk_c3_custom_speed(gk89_world *w, int id);

/* 8 Direction behavior */
int gk_c3_8dir_allows_sliding(gk89_world *w, int id);
int gk_c3_8dir_compare_speed(gk89_world *w, int id, int op, gk89_fix value);
int gk_c3_8dir_is_enabled(gk89_world *w, int id);
int gk_c3_8dir_is_moving(gk89_world *w, int id);
void gk_c3_8dir_reverse(gk89_world *w, int id);
void gk_c3_8dir_set_acceleration(gk89_world *w, int id, gk89_fix v);
void gk_c3_8dir_set_deceleration(gk89_world *w, int id, gk89_fix v);
void gk_c3_8dir_set_allow_sliding(gk89_world *w, int id, int enabled);
void gk_c3_8dir_set_max_speed(gk89_world *w, int id, gk89_fix v);
void gk_c3_8dir_set_default_controls(gk89_world *w, int id, int enabled);
void gk_c3_8dir_set_enabled(gk89_world *w, int id, int enabled);
void gk_c3_8dir_set_ignoring_input(gk89_world *w, int id, int enabled);
void gk_c3_8dir_set_speed(gk89_world *w, int id, gk89_fix v);
void gk_c3_8dir_set_vector_x(gk89_world *w, int id, gk89_fix v);
void gk_c3_8dir_set_vector_y(gk89_world *w, int id, gk89_fix v);
void gk_c3_8dir_simulate_control(gk89_world *w, int id, int control);
void gk_c3_8dir_stop(gk89_world *w, int id);
gk89_fix gk_c3_8dir_acceleration(gk89_world *w, int id);
gk89_fix gk_c3_8dir_deceleration(gk89_world *w, int id);
gk89_fix gk_c3_8dir_max_speed(gk89_world *w, int id);
int gk_c3_8dir_moving_angle(gk89_world *w, int id);
gk89_fix gk_c3_8dir_speed(gk89_world *w, int id);
gk89_fix gk_c3_8dir_vector_x(gk89_world *w, int id);
gk89_fix gk_c3_8dir_vector_y(gk89_world *w, int id);

/* Tile Movement behavior */
int gk_c3_tile_can_move_to(gk89_world *w, int id, int col, int row);
int gk_c3_tile_can_move_in_direction(gk89_world *w, int id, int control, int cells);
int gk_c3_tile_is_enabled(gk89_world *w, int id);
int gk_c3_tile_is_moving(gk89_world *w, int id);
int gk_c3_tile_is_moving_in_direction(gk89_world *w, int id, int control);
void gk_c3_tile_set_default_controls(gk89_world *w, int id, int enabled);
void gk_c3_tile_set_enabled(gk89_world *w, int id, int enabled);
void gk_c3_tile_set_grid_dimensions(gk89_world *w, int id, gk89_fix gw, gk89_fix gh, gk89_fix ox, gk89_fix oy);
void gk_c3_tile_set_grid_position(gk89_world *w, int id, int col, int row, int instant);
void gk_c3_tile_set_ignoring_input(gk89_world *w, int id, int enabled);
void gk_c3_tile_set_speed(gk89_world *w, int id, gk89_fix sx, gk89_fix sy);
void gk_c3_tile_simulate_control(gk89_world *w, int id, int control);
int gk_c3_tile_grid_x(gk89_world *w, int id);
int gk_c3_tile_grid_y(gk89_world *w, int id);
int gk_c3_tile_grid_target_x(gk89_world *w, int id);
int gk_c3_tile_grid_target_y(gk89_world *w, int id);
gk89_fix gk_c3_tile_target_x(gk89_world *w, int id);
gk89_fix gk_c3_tile_target_y(gk89_world *w, int id);
gk89_fix gk_c3_tile_speed_x(gk89_world *w, int id);
gk89_fix gk_c3_tile_speed_y(gk89_world *w, int id);

/* v0.2: Construct scripting-style camelCase aliases. */
#define gk_c3_platform_isOnFloor gk_c3_platform_is_on_floor
#define gk_c3_platform_isByWall gk_c3_platform_is_by_wall
#define gk_c3_platform_isJumping gk_c3_platform_is_jumping
#define gk_c3_platform_isFalling gk_c3_platform_is_falling
#define gk_c3_platform_isMoving gk_c3_platform_is_moving
#define gk_c3_platform_vectorX gk_c3_platform_vector_x
#define gk_c3_platform_vectorY gk_c3_platform_vector_y
#define gk_c3_platform_setVectorX gk_c3_platform_set_vector_x
#define gk_c3_platform_setVectorY gk_c3_platform_set_vector_y
#define gk_c3_bullet_angleOfMotion gk_c3_bullet_angle_of_motion
#define gk_c3_bullet_distanceTravelled gk_c3_bullet_distance_travelled
#define gk_c3_bullet_bounceOffSolids gk_c3_bullet_set_bounce_off_solids

#ifdef __cplusplus
}
#endif

#endif
