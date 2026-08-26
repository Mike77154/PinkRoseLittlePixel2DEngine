#include "gk89_construct.h"

static int c3_cmp(gk89_fix a, int op, gk89_fix b)
{
    if (op == 0) return a == b;
    if (op == 1) return a != b;
    if (op == 2) return a < b;
    if (op == 3) return a <= b;
    if (op == 4) return a > b;
    if (op == 5) return a >= b;
    return 0;
}

static gk89_obj *c3_obj(gk89_world *w, int id)
{
    return gk89_world_get(w, id);
}

static gk89_fix c3_speed_of(gk89_world *w, int id)
{
    gk89_obj *o;
    o = c3_obj(w, id);
    if (o == 0) return 0;
    return gk89_length_approx(o->vx, o->vy);
}

static void c3_set_enabled_flag(gk89_world *w, int id, unsigned int flag, int enabled)
{
    gk89_obj *o;
    o = c3_obj(w, id);
    if (o == 0) return;
    if (enabled) o->flags |= flag | GK89_FLAG_ENABLED;
    else o->flags &= ~flag;
}

static int c3_event_seen(gk89_world *w, int id, int type)
{
    if (w == 0) return 0;
    return gk89_out_seen(&w->out, id, type);
}

int gk_c3_is_overlapping(gk89_world *w, int self_id, int obj)
{
    return gk89_touch(w, self_id, obj);
}

int gk_c3_is_overlapping_at_offset(gk89_world *w, int self_id, gk89_fix ox, gk89_fix oy, int obj)
{
    gk89_obj *o;
    o = c3_obj(w, self_id);
    if (o == 0) return 0;
    return gk89_meet_at(w, self_id, o->rect.x + ox, o->rect.y + oy, obj);
}

int gk_c3_on_collision(gk89_world *w, int self_id, int obj)
{
    int hit;
    gk89_obj *o;
    o = c3_obj(w, self_id);
    if (o == 0) return 0;
    hit = gk89_hit_at(w, self_id, o->rect.x, o->rect.y, obj);
    if (hit != GK89_ID_NONE) {
        gk89_out_emit(&w->out, GK89_EVENT_COLLISION, self_id, hit, o->rect.x, o->rect.y, 0, 0);
        return 1;
    }
    return 0;
}

int gk_c3_solid_is_enabled(gk89_world *w, int id)
{
    return gk89_obj_has_flag(w, id, GK89_FLAG_SOLID) && gk89_obj_has_flag(w, id, GK89_FLAG_ENABLED);
}

void gk_c3_solid_set_enabled(gk89_world *w, int id, int enabled)
{
    c3_set_enabled_flag(w, id, GK89_FLAG_SOLID, enabled);
}

void gk_c3_solid_set_tags(gk89_world *w, int id, gk89_u32 tags)
{
    gk89_obj_set_tags(w, id, tags);
}

gk89_u32 gk_c3_solid_tags(gk89_world *w, int id)
{
    gk89_obj *o;
    o = c3_obj(w, id);
    if (o == 0) return 0ul;
    return o->tags;
}

int gk_c3_jumpthru_is_enabled(gk89_world *w, int id)
{
    return gk89_obj_has_flag(w, id, GK89_FLAG_JUMPTHRU) && gk89_obj_has_flag(w, id, GK89_FLAG_ENABLED);
}

void gk_c3_jumpthru_set_enabled(gk89_world *w, int id, int enabled)
{
    c3_set_enabled_flag(w, id, GK89_FLAG_JUMPTHRU, enabled);
}

int gk_c3_platform_compare_speed(gk89_world *w, int id, int op, gk89_fix value)
{
    return c3_cmp(c3_speed_of(w, id), op, value);
}

int gk_c3_platform_is_by_wall(gk89_world *w, int id, int side)
{
    if (side < 0) return gk89_is_by_wall_left(w, id);
    if (side > 0) return gk89_is_by_wall_right(w, id);
    return gk89_is_by_wall(w, id);
}

int gk_c3_platform_is_double_jump_enabled(gk89_world *w, int id)
{
    gk89_obj *o;
    o = c3_obj(w, id);
    if (o == 0) return 0;
    return o->double_jump_enabled;
}

int gk_c3_platform_is_enabled(gk89_world *w, int id)
{
    return gk89_obj_has_flag(w, id, GK89_FLAG_ENABLED);
}

int gk_c3_platform_is_falling(gk89_world *w, int id) { return gk89_is_falling(w, id); }
int gk_c3_platform_is_jumping(gk89_world *w, int id) { return gk89_is_jumping(w, id); }
int gk_c3_platform_is_moving(gk89_world *w, int id) { return gk89_is_moving(w, id); }
int gk_c3_platform_is_on_floor(gk89_world *w, int id) { return gk89_is_on_floor(w, id); }
int gk_c3_platform_on_fall(gk89_world *w, int id) { return c3_event_seen(w, id, GK89_EVENT_LEFT_FLOOR); }
int gk_c3_platform_on_jump(gk89_world *w, int id) { return c3_event_seen(w, id, GK89_EVENT_JUMP); }
int gk_c3_platform_on_landed(gk89_world *w, int id) { return c3_event_seen(w, id, GK89_EVENT_LAND); }
int gk_c3_platform_on_moved(gk89_world *w, int id) { return c3_event_seen(w, id, GK89_EVENT_MOVE); }
int gk_c3_platform_on_stopped(gk89_world *w, int id) { return c3_event_seen(w, id, GK89_EVENT_STOP); }

void gk_c3_platform_fall_through(gk89_world *w, int id)
{
    gk89_obj *o;
    o = c3_obj(w, id);
    if (o == 0) return;
    o->fallthrough_ticks = 8;
    gk89_move(w, id, 0, GK89_ONE);
}

void gk_c3_platform_reset_double_jump(gk89_world *w, int id)
{
    gk89_obj *o;
    o = c3_obj(w, id);
    if (o != 0) o->double_jump_left = o->double_jump_enabled ? 1 : 0;
}

void gk_c3_platform_set_acceleration(gk89_world *w, int id, gk89_fix v) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) o->acceleration = v; }
void gk_c3_platform_set_deceleration(gk89_world *w, int id, gk89_fix v) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) o->deceleration = v; }
void gk_c3_platform_set_default_controls(gk89_world *w, int id, int enabled) { gk89_obj_set_flag(w, id, GK89_FLAG_DEFAULT_CONTROLS, enabled); }
void gk_c3_platform_set_double_jump(gk89_world *w, int id, int enabled) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) { o->double_jump_enabled = enabled ? 1 : 0; o->double_jump_left = enabled ? 1 : 0; } }
void gk_c3_platform_set_gravity(gk89_world *w, int id, gk89_fix v) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) o->gravity = v; }
void gk_c3_platform_set_jump_strength(gk89_world *w, int id, gk89_fix v) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) o->jump_strength = v; }
void gk_c3_platform_set_jump_sustain(gk89_world *w, int id, gk89_fix v) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) o->jump_sustain = v; }
void gk_c3_platform_set_max_fall_speed(gk89_world *w, int id, gk89_fix v) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) o->max_fall_speed = v; }
void gk_c3_platform_set_max_speed(gk89_world *w, int id, gk89_fix v) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) o->max_speed = v; }
void gk_c3_platform_set_enabled(gk89_world *w, int id, int enabled) { gk89_obj_set_flag(w, id, GK89_FLAG_ENABLED, enabled); }
void gk_c3_platform_set_vector_x(gk89_world *w, int id, gk89_fix v) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) gk89_obj_set_vel(w, id, v, o->vy); }
void gk_c3_platform_set_vector_y(gk89_world *w, int id, gk89_fix v) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) gk89_obj_set_vel(w, id, o->vx, v); }

void gk_c3_platform_simulate_control(gk89_world *w, int id, int control)
{
    gk89_obj *o;
    o = c3_obj(w, id);
    if (o == 0) return;
    if (control == GK89_CONTROL_LEFT) o->vx -= o->acceleration;
    if (control == GK89_CONTROL_RIGHT) o->vx += o->acceleration;
    if (control == GK89_CONTROL_JUMP || control == GK89_CONTROL_UP) {
        if (gk89_is_on_floor(w, id) || o->double_jump_left > 0) {
            o->vy = -o->jump_strength;
            if (!gk89_is_on_floor(w, id) && o->double_jump_left > 0) o->double_jump_left--;
            gk89_out_emit(&w->out, GK89_EVENT_JUMP, id, GK89_ID_NONE, o->rect.x, o->rect.y, 0, -GK89_ONE);
        }
    }
    if (o->max_speed > 0) {
        o->vx = GK89_CLAMP(o->vx, -o->max_speed, o->max_speed);
    }
}

gk89_fix gk_c3_platform_acceleration(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->acceleration : 0; }
gk89_fix gk_c3_platform_deceleration(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->deceleration : 0; }
gk89_fix gk_c3_platform_gravity(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->gravity : 0; }
gk89_fix gk_c3_platform_jump_strength(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->jump_strength : 0; }
gk89_fix gk_c3_platform_jump_sustain(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->jump_sustain : 0; }
gk89_fix gk_c3_platform_max_fall_speed(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->max_fall_speed : 0; }
gk89_fix gk_c3_platform_max_speed(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->max_speed : 0; }
int gk_c3_platform_moving_angle(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? gk89_point_direction(0, 0, o->vx, o->vy) : 0; }
gk89_fix gk_c3_platform_speed(gk89_world *w, int id) { return c3_speed_of(w, id); }
gk89_fix gk_c3_platform_vector_x(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->vx : 0; }
gk89_fix gk_c3_platform_vector_y(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->vy : 0; }

int gk_c3_bullet_compare_speed(gk89_world *w, int id, int op, gk89_fix value) { return c3_cmp(c3_speed_of(w, id), op, value); }
int gk_c3_bullet_compare_distance_travelled(gk89_world *w, int id, int op, gk89_fix value) { gk89_obj *o; o = c3_obj(w, id); return o ? c3_cmp(o->distance_travelled, op, value) : 0; }
int gk_c3_bullet_is_enabled(gk89_world *w, int id) { return gk89_obj_has_flag(w, id, GK89_FLAG_ENABLED); }
int gk_c3_bullet_on_step(gk89_world *w, int id) { return c3_event_seen(w, id, GK89_EVENT_STEP); }
void gk_c3_bullet_bounce_off_object(gk89_world *w, int id, int obj) { (void)obj; gk89_move_bounce_solid(w, id, 1); }
void gk_c3_bullet_set_acceleration(gk89_world *w, int id, gk89_fix v) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) o->acceleration = v; }
void gk_c3_bullet_set_bounce_off_solids(gk89_world *w, int id, int enabled) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) o->bounce_off_solids = enabled ? 1 : 0; }
void gk_c3_bullet_set_angle_of_motion(gk89_world *w, int id, int angle) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) { o->direction = angle; gk89_motion_set(w, id, angle, c3_speed_of(w, id)); } }
void gk_c3_bullet_set_distance_travelled(gk89_world *w, int id, gk89_fix v) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) o->distance_travelled = v; }
void gk_c3_bullet_set_enabled(gk89_world *w, int id, int enabled) { gk89_obj_set_flag(w, id, GK89_FLAG_ENABLED, enabled); }
void gk_c3_bullet_set_gravity(gk89_world *w, int id, gk89_fix v) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) o->gravity = v; }
void gk_c3_bullet_set_speed(gk89_world *w, int id, gk89_fix v) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) gk89_motion_set(w, id, o->direction, v); }
void gk_c3_bullet_set_vector(gk89_world *w, int id, gk89_fix vx, gk89_fix vy) { gk89_obj_set_vel(w, id, vx, vy); }
void gk_c3_bullet_stop_stepping(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) o->stepping = 0; }
gk89_fix gk_c3_bullet_acceleration(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->acceleration : 0; }
int gk_c3_bullet_angle_of_motion(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->direction : 0; }
gk89_fix gk_c3_bullet_distance_travelled(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->distance_travelled : 0; }
gk89_fix gk_c3_bullet_gravity(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->gravity : 0; }
gk89_fix gk_c3_bullet_speed(gk89_world *w, int id) { return c3_speed_of(w, id); }
gk89_fix gk_c3_bullet_vector_x(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->vx : 0; }
gk89_fix gk_c3_bullet_vector_y(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->vy : 0; }

int gk_c3_custom_compare_speed(gk89_world *w, int id, int op, gk89_fix value) { return c3_cmp(c3_speed_of(w, id), op, value); }
int gk_c3_custom_is_enabled(gk89_world *w, int id) { return gk89_obj_has_flag(w, id, GK89_FLAG_ENABLED); }
int gk_c3_custom_is_moving(gk89_world *w, int id) { return gk89_is_moving(w, id); }
int gk_c3_custom_on_horizontal_step(gk89_world *w, int id) { return c3_event_seen(w, id, GK89_EVENT_HSTEP); }
int gk_c3_custom_on_vertical_step(gk89_world *w, int id) { return c3_event_seen(w, id, GK89_EVENT_VSTEP); }
int gk_c3_custom_on_step(gk89_world *w, int id) { return c3_event_seen(w, id, GK89_EVENT_STEP); }
void gk_c3_custom_set_enabled(gk89_world *w, int id, int enabled) { gk89_obj_set_flag(w, id, GK89_FLAG_ENABLED, enabled); }
void gk_c3_custom_rotate_clockwise(gk89_world *w, int id, int degrees) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) o->direction = (o->direction + degrees) % 360; }
void gk_c3_custom_rotate_counterclockwise(gk89_world *w, int id, int degrees) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) o->direction = (o->direction - degrees) % 360; }
void gk_c3_custom_set_angle_of_motion(gk89_world *w, int id, int angle) { gk_c3_bullet_set_angle_of_motion(w, id, angle); }
void gk_c3_custom_accelerate(gk89_world *w, int id, gk89_fix amount) { gk89_obj *o; gk89_fix vx; gk89_fix vy; o = c3_obj(w, id); if (o != 0) { gk89_dir_to_vec(o->direction, amount, &vx, &vy); gk89_obj_add_vel(w, id, vx, vy); } }
void gk_c3_custom_accelerate_toward_angle(gk89_world *w, int id, int angle, gk89_fix amount) { gk89_fix vx; gk89_fix vy; gk89_dir_to_vec(angle, amount, &vx, &vy); gk89_obj_add_vel(w, id, vx, vy); }
void gk_c3_custom_accelerate_toward_position(gk89_world *w, int id, gk89_fix x, gk89_fix y, gk89_fix amount) { gk89_obj *o; int dir; o = c3_obj(w, id); if (o != 0) { dir = gk89_point_direction(o->rect.x, o->rect.y, x, y); gk_c3_custom_accelerate_toward_angle(w, id, dir, amount); } }
void gk_c3_custom_push_out_solid(gk89_world *w, int id, int mode) { gk89_move_pushout_solid(w, id, mode, GK89_DEFAULT_PUSHOUT_STEPS); }
void gk_c3_custom_push_out_solid_at_angle(gk89_world *w, int id, int angle) { gk89_move_outside_dir_solid(w, id, angle, GK89_DEFAULT_PUSHOUT_STEPS); }
void gk_c3_custom_reverse(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) gk89_obj_set_vel(w, id, -o->vx, -o->vy); }
void gk_c3_custom_set_speed(gk89_world *w, int id, gk89_fix v) { gk_c3_bullet_set_speed(w, id, v); }
void gk_c3_custom_stop(gk89_world *w, int id) { gk89_obj_stop(w, id); }
void gk_c3_custom_stop_stepping(gk89_world *w, int id) { gk_c3_bullet_stop_stepping(w, id); }
gk89_fix gk_c3_custom_dx(gk89_world *w, int id) { return gk_c3_bullet_vector_x(w, id); }
gk89_fix gk_c3_custom_dy(gk89_world *w, int id) { return gk_c3_bullet_vector_y(w, id); }
int gk_c3_custom_moving_angle(gk89_world *w, int id) { return gk_c3_platform_moving_angle(w, id); }
gk89_fix gk_c3_custom_speed(gk89_world *w, int id) { return c3_speed_of(w, id); }

int gk_c3_8dir_allows_sliding(gk89_world *w, int id) { return gk89_obj_has_flag(w, id, GK89_FLAG_ALLOW_SLIDING); }
int gk_c3_8dir_compare_speed(gk89_world *w, int id, int op, gk89_fix value) { return c3_cmp(c3_speed_of(w, id), op, value); }
int gk_c3_8dir_is_enabled(gk89_world *w, int id) { return gk89_obj_has_flag(w, id, GK89_FLAG_ENABLED); }
int gk_c3_8dir_is_moving(gk89_world *w, int id) { return gk89_is_moving(w, id); }
void gk_c3_8dir_reverse(gk89_world *w, int id) { gk_c3_custom_reverse(w, id); }
void gk_c3_8dir_set_acceleration(gk89_world *w, int id, gk89_fix v) { gk_c3_platform_set_acceleration(w, id, v); }
void gk_c3_8dir_set_deceleration(gk89_world *w, int id, gk89_fix v) { gk_c3_platform_set_deceleration(w, id, v); }
void gk_c3_8dir_set_allow_sliding(gk89_world *w, int id, int enabled) { gk89_obj_set_flag(w, id, GK89_FLAG_ALLOW_SLIDING, enabled); }
void gk_c3_8dir_set_max_speed(gk89_world *w, int id, gk89_fix v) { gk_c3_platform_set_max_speed(w, id, v); }
void gk_c3_8dir_set_default_controls(gk89_world *w, int id, int enabled) { gk89_obj_set_flag(w, id, GK89_FLAG_DEFAULT_CONTROLS, enabled); }
void gk_c3_8dir_set_enabled(gk89_world *w, int id, int enabled) { gk89_obj_set_flag(w, id, GK89_FLAG_ENABLED, enabled); }
void gk_c3_8dir_set_ignoring_input(gk89_world *w, int id, int enabled) { gk89_obj_set_flag(w, id, GK89_FLAG_IGNORE_INPUT, enabled); }
void gk_c3_8dir_set_speed(gk89_world *w, int id, gk89_fix v) { gk_c3_bullet_set_speed(w, id, v); }
void gk_c3_8dir_set_vector_x(gk89_world *w, int id, gk89_fix v) { gk_c3_platform_set_vector_x(w, id, v); }
void gk_c3_8dir_set_vector_y(gk89_world *w, int id, gk89_fix v) { gk_c3_platform_set_vector_y(w, id, v); }
void gk_c3_8dir_simulate_control(gk89_world *w, int id, int control) { gk_c3_platform_simulate_control(w, id, control); }
void gk_c3_8dir_stop(gk89_world *w, int id) { gk89_obj_stop(w, id); }
gk89_fix gk_c3_8dir_acceleration(gk89_world *w, int id) { return gk_c3_platform_acceleration(w, id); }
gk89_fix gk_c3_8dir_deceleration(gk89_world *w, int id) { return gk_c3_platform_deceleration(w, id); }
gk89_fix gk_c3_8dir_max_speed(gk89_world *w, int id) { return gk_c3_platform_max_speed(w, id); }
int gk_c3_8dir_moving_angle(gk89_world *w, int id) { return gk_c3_platform_moving_angle(w, id); }
gk89_fix gk_c3_8dir_speed(gk89_world *w, int id) { return c3_speed_of(w, id); }
gk89_fix gk_c3_8dir_vector_x(gk89_world *w, int id) { return gk_c3_platform_vector_x(w, id); }
gk89_fix gk_c3_8dir_vector_y(gk89_world *w, int id) { return gk_c3_platform_vector_y(w, id); }

int gk_c3_tile_grid_x(gk89_world *w, int id)
{
    gk89_obj *o;
    o = c3_obj(w, id);
    if (o == 0 || o->grid_w == 0) return 0;
    return GK89_TO_INT((o->rect.x - o->grid_off_x) / o->grid_w * GK89_ONE);
}

int gk_c3_tile_grid_y(gk89_world *w, int id)
{
    gk89_obj *o;
    o = c3_obj(w, id);
    if (o == 0 || o->grid_h == 0) return 0;
    return GK89_TO_INT((o->rect.y - o->grid_off_y) / o->grid_h * GK89_ONE);
}

int gk_c3_tile_can_move_to(gk89_world *w, int id, int col, int row)
{
    gk89_obj *o;
    gk89_fix x;
    gk89_fix y;
    o = c3_obj(w, id);
    if (o == 0) return 0;
    x = o->grid_off_x + o->grid_w * col;
    y = o->grid_off_y + o->grid_h * row;
    return gk89_can_move_to(w, id, x, y);
}

int gk_c3_tile_can_move_in_direction(gk89_world *w, int id, int control, int cells)
{
    int gx;
    int gy;
    gx = gk_c3_tile_grid_x(w, id);
    gy = gk_c3_tile_grid_y(w, id);
    if (control == GK89_CONTROL_LEFT) gx -= cells;
    if (control == GK89_CONTROL_RIGHT) gx += cells;
    if (control == GK89_CONTROL_UP) gy -= cells;
    if (control == GK89_CONTROL_DOWN) gy += cells;
    return gk_c3_tile_can_move_to(w, id, gx, gy);
}

int gk_c3_tile_is_enabled(gk89_world *w, int id) { return gk89_obj_has_flag(w, id, GK89_FLAG_ENABLED); }
int gk_c3_tile_is_moving(gk89_world *w, int id) { return gk89_is_moving(w, id); }
int gk_c3_tile_is_moving_in_direction(gk89_world *w, int id, int control)
{
    gk89_obj *o;
    o = c3_obj(w, id);
    if (o == 0) return 0;
    if (control == GK89_CONTROL_LEFT) return o->vx < 0;
    if (control == GK89_CONTROL_RIGHT) return o->vx > 0;
    if (control == GK89_CONTROL_UP) return o->vy < 0;
    if (control == GK89_CONTROL_DOWN) return o->vy > 0;
    return 0;
}
void gk_c3_tile_set_default_controls(gk89_world *w, int id, int enabled) { gk89_obj_set_flag(w, id, GK89_FLAG_DEFAULT_CONTROLS, enabled); }
void gk_c3_tile_set_enabled(gk89_world *w, int id, int enabled) { gk89_obj_set_flag(w, id, GK89_FLAG_ENABLED, enabled); }
void gk_c3_tile_set_grid_dimensions(gk89_world *w, int id, gk89_fix gw, gk89_fix gh, gk89_fix ox, gk89_fix oy) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) { o->grid_w = gw; o->grid_h = gh; o->grid_off_x = ox; o->grid_off_y = oy; } }
void gk_c3_tile_set_grid_position(gk89_world *w, int id, int col, int row, int instant) { gk89_obj *o; gk89_fix x; gk89_fix y; o = c3_obj(w, id); if (o != 0) { x = o->grid_off_x + o->grid_w * col; y = o->grid_off_y + o->grid_h * row; o->grid_target_x = col; o->grid_target_y = row; if (instant) gk89_obj_set_pos(w, id, x, y); else gk89_obj_set_vel(w, id, x > o->rect.x ? o->tile_speed_x : (x < o->rect.x ? -o->tile_speed_x : 0), y > o->rect.y ? o->tile_speed_y : (y < o->rect.y ? -o->tile_speed_y : 0)); } }
void gk_c3_tile_set_ignoring_input(gk89_world *w, int id, int enabled) { gk89_obj_set_flag(w, id, GK89_FLAG_IGNORE_INPUT, enabled); }
void gk_c3_tile_set_speed(gk89_world *w, int id, gk89_fix sx, gk89_fix sy) { gk89_obj *o; o = c3_obj(w, id); if (o != 0) { o->tile_speed_x = sx; o->tile_speed_y = sy; } }
void gk_c3_tile_simulate_control(gk89_world *w, int id, int control) { if (gk_c3_tile_can_move_in_direction(w, id, control, 1)) { int gx; int gy; gx = gk_c3_tile_grid_x(w, id); gy = gk_c3_tile_grid_y(w, id); if (control == GK89_CONTROL_LEFT) gx--; if (control == GK89_CONTROL_RIGHT) gx++; if (control == GK89_CONTROL_UP) gy--; if (control == GK89_CONTROL_DOWN) gy++; gk_c3_tile_set_grid_position(w, id, gx, gy, 1); } }
int gk_c3_tile_grid_target_x(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->grid_target_x : 0; }
int gk_c3_tile_grid_target_y(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->grid_target_y : 0; }
gk89_fix gk_c3_tile_target_x(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->grid_off_x + o->grid_w * o->grid_target_x : 0; }
gk89_fix gk_c3_tile_target_y(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->grid_off_y + o->grid_h * o->grid_target_y : 0; }
gk89_fix gk_c3_tile_speed_x(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->tile_speed_x : 0; }
gk89_fix gk_c3_tile_speed_y(gk89_world *w, int id) { gk89_obj *o; o = c3_obj(w, id); return o ? o->tile_speed_y : 0; }
