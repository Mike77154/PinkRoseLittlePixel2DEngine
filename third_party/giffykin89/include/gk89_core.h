#ifndef GK89_CORE_H
#define GK89_CORE_H

#include "gk89_fixed.h"
#include "gk89_output.h"

#define GK89_ID_NONE (-1)
#define GK89_TARGET_ANY (-1000)
#define GK89_TARGET_SOLID (-1001)
#define GK89_TARGET_JUMPTHRU (-1002)
#define GK89_TARGET_TRIGGER (-1003)
#define GK89_TARGET_SLOPE (-1004)

#define GK89_TARGET_TYPE(t) (t)

#define GK89_FLAG_ACTIVE 0x0001u
#define GK89_FLAG_ENABLED 0x0002u
#define GK89_FLAG_SOLID 0x0004u
#define GK89_FLAG_JUMPTHRU 0x0008u
#define GK89_FLAG_TRIGGER 0x0010u
#define GK89_FLAG_SENSOR 0x0020u
#define GK89_FLAG_SLOPE 0x0040u
#define GK89_FLAG_ONEWAY 0x0080u
#define GK89_FLAG_PLATFORM 0x0100u
#define GK89_FLAG_BULLET 0x0200u
#define GK89_FLAG_EIGHT_DIR 0x0400u
#define GK89_FLAG_TILE_MOVE 0x0800u
#define GK89_FLAG_CUSTOM_MOVE 0x1000u
#define GK89_FLAG_IGNORE_INPUT 0x2000u
#define GK89_FLAG_DEFAULT_CONTROLS 0x4000u
#define GK89_FLAG_ALLOW_SLIDING 0x8000u

#define GK89_SIDE_LEFT (-1)
#define GK89_SIDE_ANY 0
#define GK89_SIDE_RIGHT 1

#define GK89_PUSH_NEAREST 0
#define GK89_PUSH_UP 1
#define GK89_PUSH_DOWN 2
#define GK89_PUSH_LEFT 3
#define GK89_PUSH_RIGHT 4
#define GK89_PUSH_OPPOSITE 5

#define GK89_TAG0 0x00000001ul
#define GK89_TAG1 0x00000002ul
#define GK89_TAG2 0x00000004ul
#define GK89_TAG3 0x00000008ul
#define GK89_TAG4 0x00000010ul
#define GK89_TAG5 0x00000020ul
#define GK89_TAG6 0x00000040ul
#define GK89_TAG7 0x00000080ul
#define GK89_TAG8 0x00000100ul
#define GK89_TAG9 0x00000200ul
#define GK89_TAG10 0x00000400ul
#define GK89_TAG11 0x00000800ul
#define GK89_TAG12 0x00001000ul
#define GK89_TAG13 0x00002000ul
#define GK89_TAG14 0x00004000ul
#define GK89_TAG15 0x00008000ul
#define GK89_TAG16 0x00010000ul
#define GK89_TAG17 0x00020000ul
#define GK89_TAG18 0x00040000ul
#define GK89_TAG19 0x00080000ul
#define GK89_TAG20 0x00100000ul
#define GK89_TAG21 0x00200000ul
#define GK89_TAG22 0x00400000ul
#define GK89_TAG23 0x00800000ul
#define GK89_TAG24 0x01000000ul
#define GK89_TAG25 0x02000000ul
#define GK89_TAG26 0x04000000ul
#define GK89_TAG27 0x08000000ul
#define GK89_TAG28 0x10000000ul
#define GK89_TAG29 0x20000000ul
#define GK89_TAG30 0x40000000ul
#define GK89_TAG31 0x80000000ul

typedef struct gk89_rect {
    gk89_fix x;
    gk89_fix y;
    gk89_fix w;
    gk89_fix h;
} gk89_rect;

typedef struct gk89_contact_state {
    int touching_any;
    int touching_solid;
    int touching_jumpthru;
    int touching_slope;
    int on_floor;
    int under_ceiling;
    int by_wall;
    int by_wall_left;
    int by_wall_right;
    int is_moving;
    int is_jumping;
    int is_falling;
    int is_rising;
    int is_airborne;
    int is_landing;
    int was_on_floor;
    int was_moving;
    int floor_id;
    int ceiling_id;
    int wall_left_id;
    int wall_right_id;
    int last_hit_id;
    gk89_fix floor_nx;
    gk89_fix floor_ny;
    gk89_fix wall_nx;
    gk89_fix wall_ny;
} gk89_contact_state;

typedef struct gk89_obj {
    int id;
    int type;
    int family;
    int layer;
    gk89_u32 tags;
    unsigned int flags;
    gk89_rect rect;
    gk89_fix prev_x;
    gk89_fix prev_y;
    gk89_fix start_x;
    gk89_fix start_y;
    gk89_fix vx;
    gk89_fix vy;
    gk89_fix ax;
    gk89_fix ay;
    gk89_fix speed;
    int direction;
    gk89_fix gravity;
    int gravity_direction;
    gk89_fix friction;
    gk89_fix max_speed;
    gk89_fix max_fall_speed;
    gk89_fix acceleration;
    gk89_fix deceleration;
    gk89_fix jump_strength;
    gk89_fix jump_sustain;
    int double_jump_enabled;
    int double_jump_left;
    int bounce_off_solids;
    int set_angle;
    int stepping;
    gk89_fix distance_travelled;
    gk89_fix grid_w;
    gk89_fix grid_h;
    gk89_fix grid_off_x;
    gk89_fix grid_off_y;
    int grid_target_x;
    int grid_target_y;
    gk89_fix tile_speed_x;
    gk89_fix tile_speed_y;
    int fallthrough_ticks;
    int user_i0;
    int user_i1;
    gk89_fix user_fx0;
    gk89_fix user_fx1;
    gk89_contact_state contact;
} gk89_obj;

typedef struct gk89_result_list {
    int ids[GK89_MAX_RESULTS];
    int count;
    int overflowed;
} gk89_result_list;

typedef struct gk89_ray_hit {
    int hit;
    int id;
    gk89_fix x;
    gk89_fix y;
    gk89_fix nx;
    gk89_fix ny;
    int steps;
} gk89_ray_hit;

typedef struct gk89_world {
    gk89_obj objects[GK89_MAX_OBJECTS];
    int count;
    gk89_output out;
    gk89_u32 rng;
} gk89_world;

#ifdef __cplusplus
extern "C" {
#endif

void gk89_world_init(gk89_world *w);
int gk89_world_add(gk89_world *w, int type, gk89_fix x, gk89_fix y, gk89_fix rw, gk89_fix rh, unsigned int flags);
gk89_obj *gk89_world_get(gk89_world *w, int id);
const gk89_obj *gk89_world_get_const(const gk89_world *w, int id);
void gk89_world_remove(gk89_world *w, int id);
void gk89_world_clear(gk89_world *w);

void gk89_result_clear(gk89_result_list *list);
int gk89_result_add(gk89_result_list *list, int id);

void gk89_obj_set_rect(gk89_world *w, int id, gk89_fix x, gk89_fix y, gk89_fix rw, gk89_fix rh);
void gk89_obj_set_pos(gk89_world *w, int id, gk89_fix x, gk89_fix y);
void gk89_obj_set_vel(gk89_world *w, int id, gk89_fix vx, gk89_fix vy);
void gk89_obj_add_vel(gk89_world *w, int id, gk89_fix vx, gk89_fix vy);
void gk89_obj_stop(gk89_world *w, int id);
void gk89_obj_set_flag(gk89_world *w, int id, unsigned int flag, int enabled);
int gk89_obj_has_flag(const gk89_world *w, int id, unsigned int flag);
void gk89_obj_set_tags(gk89_world *w, int id, gk89_u32 tags);
void gk89_obj_add_tags(gk89_world *w, int id, gk89_u32 tags);
void gk89_obj_clear_tags(gk89_world *w, int id, gk89_u32 tags);
int gk89_obj_has_tags(const gk89_world *w, int id, gk89_u32 tags);

void gk89_obj_set_type(gk89_world *w, int id, int type);
void gk89_obj_set_family(gk89_world *w, int id, int family);
void gk89_obj_set_layer(gk89_world *w, int id, int layer);
void gk89_obj_set_user_i(gk89_world *w, int id, int slot, int value);
void gk89_obj_set_user_fx(gk89_world *w, int id, int slot, gk89_fix value);
int gk89_obj_user_i(const gk89_world *w, int id, int slot);
gk89_fix gk89_obj_user_fx(const gk89_world *w, int id, int slot);

int gk89_rect_overlap(gk89_rect a, gk89_rect b);
int gk89_point_in_rect(gk89_fix px, gk89_fix py, gk89_rect r);
int gk89_point_in_circle(gk89_fix px, gk89_fix py, gk89_fix cx, gk89_fix cy, gk89_fix radius);
int gk89_point_in_triangle(gk89_fix px, gk89_fix py, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, gk89_fix x3, gk89_fix y3);
int gk89_rectangle_in_rectangle(gk89_rect a, gk89_rect b);
int gk89_rectangle_in_circle(gk89_rect a, gk89_fix cx, gk89_fix cy, gk89_fix radius);
int gk89_rectangle_in_triangle(gk89_rect a, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, gk89_fix x3, gk89_fix y3);

int gk89_match_target(const gk89_obj *obj, int self_id, int target);
int gk89_match_tag(const gk89_obj *obj, int self_id, gk89_u32 tags);
int gk89_hit_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int target);
int gk89_meet_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int target);
int gk89_hit_tag_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, gk89_u32 tags);
int gk89_meet_tag_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, gk89_u32 tags);

int gk89_hit_list_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int target, gk89_result_list *list);
int gk89_hit_family_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int family);
int gk89_meet_family_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int family);
int gk89_hit_layer_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int layer);
int gk89_meet_layer_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int layer);
int gk89_hit_rect(gk89_world *w, int self_id, gk89_rect r, int target);
int gk89_hit_rect_list(gk89_world *w, int self_id, gk89_rect r, int target, gk89_result_list *list);
int gk89_hit_point(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int target);
int gk89_hit_point_list(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int target, gk89_result_list *list);
int gk89_hit_circle(gk89_world *w, int self_id, gk89_fix cx, gk89_fix cy, gk89_fix radius, int target);
int gk89_hit_circle_list(gk89_world *w, int self_id, gk89_fix cx, gk89_fix cy, gk89_fix radius, int target, gk89_result_list *list);
int gk89_hit_line(gk89_world *w, int self_id, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int target);
int gk89_hit_line_list(gk89_world *w, int self_id, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int target, gk89_result_list *list);

int gk89_meet_rect(gk89_world *w, int self_id, gk89_rect r, int target);
int gk89_meet_point(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int target);
int gk89_meet_circle(gk89_world *w, int self_id, gk89_fix cx, gk89_fix cy, gk89_fix radius, int target);
int gk89_meet_line(gk89_world *w, int self_id, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int target);
int gk89_ray_cast(gk89_world *w, int self_id, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int target, gk89_ray_hit *out);

int gk89_touch(gk89_world *w, int self_id, int target);
int gk89_touch_tag(gk89_world *w, int self_id, gk89_u32 tags);
void gk89_update_contacts(gk89_world *w, int self_id);
void gk89_update_all_contacts(gk89_world *w);

int gk89_is_on_floor(gk89_world *w, int self_id);
int gk89_is_by_wall(gk89_world *w, int self_id);
int gk89_is_by_wall_left(gk89_world *w, int self_id);
int gk89_is_by_wall_right(gk89_world *w, int self_id);
int gk89_is_under_ceiling(gk89_world *w, int self_id);
int gk89_is_moving(gk89_world *w, int self_id);
int gk89_is_stopped(gk89_world *w, int self_id);
int gk89_is_jumping(gk89_world *w, int self_id);
int gk89_is_falling(gk89_world *w, int self_id);
int gk89_is_rising(gk89_world *w, int self_id);
int gk89_is_airborne(gk89_world *w, int self_id);
int gk89_is_landing(gk89_world *w, int self_id);
int gk89_is_on_jumpthru(gk89_world *w, int self_id);
int gk89_is_on_slope(gk89_world *w, int self_id);

int gk89_can_move(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy);
int gk89_can_move_to(gk89_world *w, int self_id, gk89_fix x, gk89_fix y);
int gk89_can_move_dir(gk89_world *w, int self_id, int dir, int pixels);

int gk89_can_move_against(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy, int target);
void gk89_move_slide(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy, int target);
void gk89_move_contact_vec(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy, int target);
void gk89_move_contact_dir(gk89_world *w, int self_id, int dir, int maxdist_pixels, int target);
void gk89_move_outside_dir(gk89_world *w, int self_id, int dir, int maxdist_pixels, int target);
void gk89_move_pushout(gk89_world *w, int self_id, int mode, int maxdist_pixels, int target);
void gk89_move_bounce(gk89_world *w, int self_id, int target, int advanced);
void gk89_world_step(gk89_world *w, gk89_fix dt);
void gk89_obj_tick_fallthrough(gk89_world *w, int self_id);
void gk89_move(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy);
void gk89_move_to(gk89_world *w, int self_id, gk89_fix x, gk89_fix y);
void gk89_move_slide_solid(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy);
void gk89_move_contact_vec_solid(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy);
void gk89_move_contact_dir_solid(gk89_world *w, int self_id, int dir, int maxdist_pixels);
void gk89_move_outside_dir_solid(gk89_world *w, int self_id, int dir, int maxdist_pixels);
void gk89_move_pushout_solid(gk89_world *w, int self_id, int mode, int maxdist_pixels);
void gk89_move_bounce_solid(gk89_world *w, int self_id, int advanced);
void gk89_move_and_collide(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy, int target);
void gk89_move_snap(gk89_world *w, int self_id, gk89_fix hsnap, gk89_fix vsnap);
int gk89_place_snapped(gk89_world *w, int self_id, gk89_fix hsnap, gk89_fix vsnap);
void gk89_move_wrap(gk89_world *w, int self_id, int hor, int vert, gk89_fix margin, gk89_rect bounds);
void gk89_move_random(gk89_world *w, int self_id, gk89_fix hsnap, gk89_fix vsnap, int cells_x, int cells_y);

void gk89_motion_set(gk89_world *w, int self_id, int dir, gk89_fix speed);
void gk89_motion_add(gk89_world *w, int self_id, int dir, gk89_fix speed);
void gk89_dir_to_vec(int dir, gk89_fix magnitude, gk89_fix *out_x, gk89_fix *out_y);
int gk89_point_direction(gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2);
gk89_fix gk89_length_approx(gk89_fix x, gk89_fix y);

#ifdef __cplusplus
}
#endif

#endif
