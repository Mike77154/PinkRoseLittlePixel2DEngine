#include "gk89_probe.h"

static void gk89_contact_zero_public(gk89_contact_state *c)
{
    if (c == 0) {
        return;
    }
    c->touching_any = 0;
    c->touching_solid = 0;
    c->touching_jumpthru = 0;
    c->touching_slope = 0;
    c->on_floor = 0;
    c->under_ceiling = 0;
    c->by_wall = 0;
    c->by_wall_left = 0;
    c->by_wall_right = 0;
    c->is_moving = 0;
    c->is_jumping = 0;
    c->is_falling = 0;
    c->is_rising = 0;
    c->is_airborne = 0;
    c->is_landing = 0;
    c->was_on_floor = 0;
    c->was_moving = 0;
    c->floor_id = GK89_ID_NONE;
    c->ceiling_id = GK89_ID_NONE;
    c->wall_left_id = GK89_ID_NONE;
    c->wall_right_id = GK89_ID_NONE;
    c->last_hit_id = GK89_ID_NONE;
    c->floor_nx = 0;
    c->floor_ny = 0;
    c->wall_nx = 0;
    c->wall_ny = 0;
}

static int gk89_probe_count_rect(gk89_world *w, int self_id, gk89_rect rect, int target)
{
    gk89_result_list list;
    gk89_result_clear(&list);
    (void)gk89_hit_rect_list(w, self_id, rect, target, &list);
    return list.count;
}

static void gk89_probe_semantic_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, gk89_probe *p)
{
    gk89_obj *o;
    gk89_fix old_x;
    gk89_fix old_y;
    int floor_hit;
    int ceiling_hit;
    int left_hit;
    int right_hit;

    if (p == 0) {
        return;
    }
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }

    old_x = o->rect.x;
    old_y = o->rect.y;
    o->rect.x = x;
    o->rect.y = y;

    floor_hit = gk89_hit_at(w, self_id, x, y + GK89_ONE, GK89_TARGET_SOLID);
    if (floor_hit == GK89_ID_NONE) {
        floor_hit = gk89_hit_at(w, self_id, x, y + GK89_ONE, GK89_TARGET_JUMPTHRU);
    }
    ceiling_hit = gk89_hit_at(w, self_id, x, y - GK89_ONE, GK89_TARGET_SOLID);
    left_hit = gk89_hit_at(w, self_id, x - GK89_ONE, y, GK89_TARGET_SOLID);
    right_hit = gk89_hit_at(w, self_id, x + GK89_ONE, y, GK89_TARGET_SOLID);

    p->on_floor = (floor_hit != GK89_ID_NONE);
    p->under_ceiling = (ceiling_hit != GK89_ID_NONE);
    p->by_wall_left = (left_hit != GK89_ID_NONE);
    p->by_wall_right = (right_hit != GK89_ID_NONE);
    p->by_wall = p->by_wall_left || p->by_wall_right;
    p->touching_solid = gk89_meet_at(w, self_id, x, y, GK89_TARGET_SOLID);
    p->touching_jumpthru = gk89_meet_at(w, self_id, x, y, GK89_TARGET_JUMPTHRU);
    p->touching_slope = gk89_meet_at(w, self_id, x, y, GK89_TARGET_SLOPE);

    if (p->on_floor) {
        p->nx = 0;
        p->ny = -GK89_ONE;
    } else if (p->under_ceiling) {
        p->nx = 0;
        p->ny = GK89_ONE;
    } else if (p->by_wall_left) {
        p->nx = GK89_ONE;
        p->ny = 0;
    } else if (p->by_wall_right) {
        p->nx = -GK89_ONE;
        p->ny = 0;
    }

    o->rect.x = old_x;
    o->rect.y = old_y;
}

void gk89_probe_clear(gk89_probe *p)
{
    if (p == 0) {
        return;
    }
    p->hit = 0;
    p->hit_id = GK89_ID_NONE;
    p->target = GK89_TARGET_ANY;
    p->count = 0;
    p->on_floor = 0;
    p->under_ceiling = 0;
    p->by_wall = 0;
    p->by_wall_left = 0;
    p->by_wall_right = 0;
    p->touching_solid = 0;
    p->touching_jumpthru = 0;
    p->touching_slope = 0;
    p->x = 0;
    p->y = 0;
    p->nx = 0;
    p->ny = 0;
}

int gk89_probe_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int target, gk89_probe *out_probe)
{
    gk89_obj *o;
    gk89_rect r;
    int hit;
    if (out_probe != 0) {
        gk89_probe_clear(out_probe);
        out_probe->target = target;
        out_probe->x = x;
        out_probe->y = y;
    }
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return 0;
    }
    r = o->rect;
    r.x = x;
    r.y = y;
    hit = gk89_hit_rect(w, self_id, r, target);
    if (out_probe != 0) {
        out_probe->hit = (hit != GK89_ID_NONE);
        out_probe->hit_id = hit;
        out_probe->count = gk89_probe_count_rect(w, self_id, r, target);
        gk89_probe_semantic_at(w, self_id, x, y, out_probe);
    }
    return hit != GK89_ID_NONE;
}

int gk89_probe_offset(gk89_world *w, int self_id, gk89_fix ox, gk89_fix oy, int target, gk89_probe *out_probe)
{
    gk89_obj *o;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        if (out_probe != 0) {
            gk89_probe_clear(out_probe);
        }
        return 0;
    }
    return gk89_probe_at(w, self_id, o->rect.x + ox, o->rect.y + oy, target, out_probe);
}

int gk89_probe_motion(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy, int target, gk89_probe *out_probe)
{
    return gk89_probe_offset(w, self_id, dx, dy, target, out_probe);
}

int gk89_probe_line(gk89_world *w, int self_id, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int target, gk89_probe *out_probe)
{
    int hit;
    if (out_probe != 0) {
        gk89_probe_clear(out_probe);
        out_probe->target = target;
        out_probe->x = x2;
        out_probe->y = y2;
    }
    hit = gk89_hit_line(w, self_id, x1, y1, x2, y2, target);
    if (out_probe != 0) {
        gk89_result_list list;
        out_probe->hit = (hit != GK89_ID_NONE);
        out_probe->hit_id = hit;
        gk89_result_clear(&list);
        (void)gk89_hit_line_list(w, self_id, x1, y1, x2, y2, target, &list);
        out_probe->count = list.count;
    }
    return hit != GK89_ID_NONE;
}

int gk89_probe_rect(gk89_world *w, int self_id, gk89_rect rect, int target, gk89_probe *out_probe)
{
    int hit;
    if (out_probe != 0) {
        gk89_probe_clear(out_probe);
        out_probe->target = target;
        out_probe->x = rect.x;
        out_probe->y = rect.y;
    }
    hit = gk89_hit_rect(w, self_id, rect, target);
    if (out_probe != 0) {
        out_probe->hit = (hit != GK89_ID_NONE);
        out_probe->hit_id = hit;
        out_probe->count = gk89_probe_count_rect(w, self_id, rect, target);
    }
    return hit != GK89_ID_NONE;
}

int gk89_probe_circle(gk89_world *w, int self_id, gk89_fix cx, gk89_fix cy, gk89_fix radius, int target, gk89_probe *out_probe)
{
    int hit;
    if (out_probe != 0) {
        gk89_probe_clear(out_probe);
        out_probe->target = target;
        out_probe->x = cx;
        out_probe->y = cy;
    }
    hit = gk89_hit_circle(w, self_id, cx, cy, radius, target);
    if (out_probe != 0) {
        gk89_result_list list;
        out_probe->hit = (hit != GK89_ID_NONE);
        out_probe->hit_id = hit;
        gk89_result_clear(&list);
        (void)gk89_hit_circle_list(w, self_id, cx, cy, radius, target, &list);
        out_probe->count = list.count;
    }
    return hit != GK89_ID_NONE;
}

void gk89_contact_copy(gk89_world *w, int self_id, gk89_contact_state *out_contact)
{
    gk89_obj *o;
    if (out_contact == 0) {
        return;
    }
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        gk89_contact_zero_public(out_contact);
        return;
    }
    *out_contact = o->contact;
}

int gk89_contact_floor_id(gk89_world *w, int self_id)
{
    gk89_obj *o;
    o = gk89_world_get(w, self_id);
    return (o != 0) ? o->contact.floor_id : GK89_ID_NONE;
}

int gk89_contact_ceiling_id(gk89_world *w, int self_id)
{
    gk89_obj *o;
    o = gk89_world_get(w, self_id);
    return (o != 0) ? o->contact.ceiling_id : GK89_ID_NONE;
}

int gk89_contact_wall_left_id(gk89_world *w, int self_id)
{
    gk89_obj *o;
    o = gk89_world_get(w, self_id);
    return (o != 0) ? o->contact.wall_left_id : GK89_ID_NONE;
}

int gk89_contact_wall_right_id(gk89_world *w, int self_id)
{
    gk89_obj *o;
    o = gk89_world_get(w, self_id);
    return (o != 0) ? o->contact.wall_right_id : GK89_ID_NONE;
}

int gk89_contact_last_hit_id(gk89_world *w, int self_id)
{
    gk89_obj *o;
    o = gk89_world_get(w, self_id);
    return (o != 0) ? o->contact.last_hit_id : GK89_ID_NONE;
}
