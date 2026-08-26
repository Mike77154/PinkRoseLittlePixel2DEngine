#include "gk89_gamemaker.h"

static gk89_rect gm_rect(gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2)
{
    gk89_rect r;
    if (x2 < x1) {
        r.x = x2;
        r.w = x1 - x2;
    } else {
        r.x = x1;
        r.w = x2 - x1;
    }
    if (y2 < y1) {
        r.y = y2;
        r.h = y1 - y2;
    } else {
        r.y = y1;
        r.h = y2 - y1;
    }
    return r;
}

int gk_gm_place_meeting(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int obj)
{
    return gk89_meet_at(w, self_id, x, y, obj);
}

int gk_gm_place_empty(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int obj_optional)
{
    int target;
    target = obj_optional;
    if (target == GK89_ID_NONE) {
        target = GK89_TARGET_ANY;
    }
    return !gk89_meet_at(w, self_id, x, y, target);
}

int gk_gm_place_free(gk89_world *w, int self_id, gk89_fix x, gk89_fix y)
{
    return !gk89_meet_at(w, self_id, x, y, GK89_TARGET_SOLID);
}

int gk_gm_position_meeting(gk89_world *w, gk89_fix x, gk89_fix y, int obj)
{
    return gk89_hit_point(w, GK89_ID_NONE, x, y, obj) != GK89_ID_NONE;
}

int gk_gm_position_empty(gk89_world *w, gk89_fix x, gk89_fix y, int obj_optional)
{
    int target;
    target = obj_optional;
    if (target == GK89_ID_NONE) {
        target = GK89_TARGET_ANY;
    }
    return gk89_hit_point(w, GK89_ID_NONE, x, y, target) == GK89_ID_NONE;
}

int gk_gm_position_change(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int obj, int perform_events)
{
    int hit;
    hit = gk89_hit_point(w, self_id, x, y, obj);
    if (hit != GK89_ID_NONE) {
        gk89_obj_set_pos(w, self_id, x, y);
        if (perform_events) {
            gk89_out_emit(&w->out, GK89_EVENT_COLLISION, self_id, hit, x, y, 0, 0);
        }
        return 1;
    }
    return 0;
}

int gk_gm_position_destroy(gk89_world *w, gk89_fix x, gk89_fix y, int obj)
{
    int hit;
    hit = gk89_hit_point(w, GK89_ID_NONE, x, y, obj);
    if (hit != GK89_ID_NONE) {
        gk89_world_remove(w, hit);
        return 1;
    }
    return 0;
}

int gk_gm_instance_place(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int obj)
{
    return gk89_hit_at(w, self_id, x, y, obj);
}

int gk_gm_instance_place_list(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int obj, gk89_result_list *list, int ordered)
{
    gk89_obj *self;
    gk89_rect r;
    (void)ordered;
    self = gk89_world_get(w, self_id);
    if (self == 0) {
        gk89_result_clear(list);
        return 0;
    }
    r = self->rect;
    r.x = x;
    r.y = y;
    return gk89_hit_rect_list(w, self_id, r, obj, list);
}

int gk_gm_instance_position(gk89_world *w, gk89_fix x, gk89_fix y, int obj)
{
    return gk89_hit_point(w, GK89_ID_NONE, x, y, obj);
}

int gk_gm_instance_position_list(gk89_world *w, gk89_fix x, gk89_fix y, int obj, gk89_result_list *list, int ordered)
{
    (void)ordered;
    return gk89_hit_point_list(w, GK89_ID_NONE, x, y, obj, list);
}

int gk_gm_collision_point(gk89_world *w, gk89_fix x, gk89_fix y, int obj, int prec, int notme, int self_id)
{
    (void)prec;
    return gk89_hit_point(w, notme ? self_id : GK89_ID_NONE, x, y, obj);
}

int gk_gm_collision_point_list(gk89_world *w, gk89_fix x, gk89_fix y, int obj, int prec, int notme, int self_id, gk89_result_list *list, int ordered)
{
    (void)prec;
    (void)ordered;
    return gk89_hit_point_list(w, notme ? self_id : GK89_ID_NONE, x, y, obj, list);
}

int gk_gm_collision_rectangle(gk89_world *w, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int obj, int prec, int notme, int self_id)
{
    gk89_rect r;
    (void)prec;
    r = gm_rect(x1, y1, x2, y2);
    return gk89_hit_rect(w, notme ? self_id : GK89_ID_NONE, r, obj);
}

int gk_gm_collision_rectangle_list(gk89_world *w, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int obj, int prec, int notme, int self_id, gk89_result_list *list, int ordered)
{
    gk89_rect r;
    (void)prec;
    (void)ordered;
    r = gm_rect(x1, y1, x2, y2);
    return gk89_hit_rect_list(w, notme ? self_id : GK89_ID_NONE, r, obj, list);
}

int gk_gm_collision_circle(gk89_world *w, gk89_fix xc, gk89_fix yc, gk89_fix radius, int obj, int prec, int notme, int self_id)
{
    (void)prec;
    return gk89_hit_circle(w, notme ? self_id : GK89_ID_NONE, xc, yc, radius, obj);
}

int gk_gm_collision_circle_list(gk89_world *w, gk89_fix xc, gk89_fix yc, gk89_fix radius, int obj, int prec, int notme, int self_id, gk89_result_list *list, int ordered)
{
    (void)prec;
    (void)ordered;
    return gk89_hit_circle_list(w, notme ? self_id : GK89_ID_NONE, xc, yc, radius, obj, list);
}

int gk_gm_collision_ellipse(gk89_world *w, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int obj, int prec, int notme, int self_id)
{
    gk89_rect r;
    (void)prec;
    r = gm_rect(x1, y1, x2, y2);
    return gk89_hit_rect(w, notme ? self_id : GK89_ID_NONE, r, obj);
}

int gk_gm_collision_ellipse_list(gk89_world *w, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int obj, int prec, int notme, int self_id, gk89_result_list *list, int ordered)
{
    gk89_rect r;
    (void)prec;
    (void)ordered;
    r = gm_rect(x1, y1, x2, y2);
    return gk89_hit_rect_list(w, notme ? self_id : GK89_ID_NONE, r, obj, list);
}

int gk_gm_collision_line(gk89_world *w, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int obj, int prec, int notme, int self_id)
{
    (void)prec;
    return gk89_hit_line(w, notme ? self_id : GK89_ID_NONE, x1, y1, x2, y2, obj);
}

int gk_gm_collision_line_list(gk89_world *w, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int obj, int prec, int notme, int self_id, gk89_result_list *list, int ordered)
{
    (void)prec;
    (void)ordered;
    return gk89_hit_line_list(w, notme ? self_id : GK89_ID_NONE, x1, y1, x2, y2, obj, list);
}

int gk_gm_point_in_rectangle(gk89_fix px, gk89_fix py, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2)
{
    return gk89_point_in_rect(px, py, gm_rect(x1, y1, x2, y2));
}

int gk_gm_point_in_triangle(gk89_fix px, gk89_fix py, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, gk89_fix x3, gk89_fix y3)
{
    return gk89_point_in_triangle(px, py, x1, y1, x2, y2, x3, y3);
}

int gk_gm_point_in_circle(gk89_fix px, gk89_fix py, gk89_fix cx, gk89_fix cy, gk89_fix radius)
{
    return gk89_point_in_circle(px, py, cx, cy, radius);
}

int gk_gm_rectangle_in_rectangle(gk89_fix sx1, gk89_fix sy1, gk89_fix sx2, gk89_fix sy2, gk89_fix dx1, gk89_fix dy1, gk89_fix dx2, gk89_fix dy2)
{
    return gk89_rectangle_in_rectangle(gm_rect(sx1, sy1, sx2, sy2), gm_rect(dx1, dy1, dx2, dy2));
}

int gk_gm_rectangle_in_triangle(gk89_fix sx1, gk89_fix sy1, gk89_fix sx2, gk89_fix sy2, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, gk89_fix x3, gk89_fix y3)
{
    return gk89_rectangle_in_triangle(gm_rect(sx1, sy1, sx2, sy2), x1, y1, x2, y2, x3, y3);
}

int gk_gm_rectangle_in_circle(gk89_fix sx1, gk89_fix sy1, gk89_fix sx2, gk89_fix sy2, gk89_fix cx, gk89_fix cy, gk89_fix radius)
{
    return gk89_rectangle_in_circle(gm_rect(sx1, sy1, sx2, sy2), cx, cy, radius);
}

void gk_gm_motion_set(gk89_world *w, int self_id, int dir, gk89_fix speed)
{
    gk89_motion_set(w, self_id, dir, speed);
}

void gk_gm_motion_add(gk89_world *w, int self_id, int dir, gk89_fix speed)
{
    gk89_motion_add(w, self_id, dir, speed);
}

void gk_gm_move_towards_point(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, gk89_fix speed)
{
    gk89_obj *o;
    int dir;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    dir = gk89_point_direction(o->rect.x, o->rect.y, x, y);
    gk89_motion_set(w, self_id, dir, speed);
}

void gk_gm_move_bounce_all(gk89_world *w, int self_id, int advanced)
{
    gk89_move_bounce(w, self_id, GK89_TARGET_ANY, advanced);
}

void gk_gm_move_bounce_solid(gk89_world *w, int self_id, int advanced)
{
    gk89_move_bounce(w, self_id, GK89_TARGET_SOLID, advanced);
}

void gk_gm_move_contact_all(gk89_world *w, int self_id, int dir, int maxdist)
{
    gk89_move_contact_dir(w, self_id, dir, maxdist, GK89_TARGET_ANY);
}

void gk_gm_move_contact_solid(gk89_world *w, int self_id, int dir, int maxdist)
{
    gk89_move_contact_dir_solid(w, self_id, dir, maxdist);
}

void gk_gm_move_outside_all(gk89_world *w, int self_id, int dir, int maxdist)
{
    gk89_move_outside_dir(w, self_id, dir, maxdist, GK89_TARGET_ANY);
}

void gk_gm_move_outside_solid(gk89_world *w, int self_id, int dir, int maxdist)
{
    gk89_move_outside_dir_solid(w, self_id, dir, maxdist);
}

void gk_gm_move_random(gk89_world *w, int self_id, gk89_fix hsnap, gk89_fix vsnap, int cells_x, int cells_y)
{
    gk89_move_random(w, self_id, hsnap, vsnap, cells_x, cells_y);
}

void gk_gm_move_snap(gk89_world *w, int self_id, gk89_fix hsnap, gk89_fix vsnap)
{
    gk89_move_snap(w, self_id, hsnap, vsnap);
}

void gk_gm_move_wrap(gk89_world *w, int self_id, int hor, int vert, gk89_fix margin, gk89_rect bounds)
{
    gk89_move_wrap(w, self_id, hor, vert, margin, bounds);
}

int gk_gm_place_snapped(gk89_world *w, int self_id, gk89_fix hsnap, gk89_fix vsnap)
{
    return gk89_place_snapped(w, self_id, hsnap, vsnap);
}

void gk_gm_move_and_collide(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy, int obj)
{
    gk89_move_and_collide(w, self_id, dx, dy, obj);
}
