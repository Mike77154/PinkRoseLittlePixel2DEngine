#include "gk89_core.h"

static int gk89_is_active(const gk89_obj *o)
{
    if (o == 0) {
        return 0;
    }
    return ((o->flags & GK89_FLAG_ACTIVE) != 0u) && ((o->flags & GK89_FLAG_ENABLED) != 0u);
}

static void gk89_zero_contact(gk89_contact_state *c)
{
    int was_floor;
    int was_moving;
    if (c == 0) {
        return;
    }
    was_floor = c->on_floor;
    was_moving = c->is_moving;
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
    c->was_on_floor = was_floor;
    c->was_moving = was_moving;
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

void gk89_world_init(gk89_world *w)
{
    int i;
    if (w == 0) {
        return;
    }
    w->count = 0;
    w->rng = 0x12345678ul;
    gk89_out_init(&w->out);
    for (i = 0; i < GK89_MAX_OBJECTS; ++i) {
        w->objects[i].id = i;
        w->objects[i].type = 0;
        w->objects[i].family = 0;
        w->objects[i].layer = 0;
        w->objects[i].tags = 0ul;
        w->objects[i].flags = 0u;
        w->objects[i].rect.x = 0;
        w->objects[i].rect.y = 0;
        w->objects[i].rect.w = 0;
        w->objects[i].rect.h = 0;
        w->objects[i].prev_x = 0;
        w->objects[i].prev_y = 0;
        w->objects[i].start_x = 0;
        w->objects[i].start_y = 0;
        w->objects[i].vx = 0;
        w->objects[i].vy = 0;
        w->objects[i].ax = 0;
        w->objects[i].ay = 0;
        w->objects[i].speed = 0;
        w->objects[i].direction = 0;
        w->objects[i].gravity = 0;
        w->objects[i].gravity_direction = 270;
        w->objects[i].friction = 0;
        w->objects[i].max_speed = 0;
        w->objects[i].max_fall_speed = 0;
        w->objects[i].acceleration = 0;
        w->objects[i].deceleration = 0;
        w->objects[i].jump_strength = 0;
        w->objects[i].jump_sustain = 0;
        w->objects[i].double_jump_enabled = 0;
        w->objects[i].double_jump_left = 0;
        w->objects[i].bounce_off_solids = 0;
        w->objects[i].set_angle = 0;
        w->objects[i].stepping = 0;
        w->objects[i].distance_travelled = 0;
        w->objects[i].grid_w = GK89_FROM_INT(16);
        w->objects[i].grid_h = GK89_FROM_INT(16);
        w->objects[i].grid_off_x = 0;
        w->objects[i].grid_off_y = 0;
        w->objects[i].grid_target_x = 0;
        w->objects[i].grid_target_y = 0;
        w->objects[i].tile_speed_x = 0;
        w->objects[i].tile_speed_y = 0;
        w->objects[i].fallthrough_ticks = 0;
        w->objects[i].user_i0 = 0;
        w->objects[i].user_i1 = 0;
        w->objects[i].user_fx0 = 0;
        w->objects[i].user_fx1 = 0;
        gk89_zero_contact(&w->objects[i].contact);
    }
}

void gk89_world_clear(gk89_world *w)
{
    gk89_world_init(w);
}

int gk89_world_add(gk89_world *w, int type, gk89_fix x, gk89_fix y, gk89_fix rw, gk89_fix rh, unsigned int flags)
{
    int id;
    gk89_obj *o;
    if (w == 0) {
        return GK89_ID_NONE;
    }
    if (w->count >= GK89_MAX_OBJECTS) {
        return GK89_ID_NONE;
    }
    id = w->count;
    o = &w->objects[id];
    w->count++;
    o->id = id;
    o->type = type;
    o->family = type;
    o->layer = 0;
    o->tags = 0ul;
    o->flags = flags | GK89_FLAG_ACTIVE | GK89_FLAG_ENABLED;
    o->rect.x = x;
    o->rect.y = y;
    o->rect.w = rw;
    o->rect.h = rh;
    o->prev_x = x;
    o->prev_y = y;
    o->start_x = x;
    o->start_y = y;
    o->vx = 0;
    o->vy = 0;
    o->ax = 0;
    o->ay = 0;
    o->speed = 0;
    o->direction = 0;
    o->gravity = 0;
    o->gravity_direction = 270;
    o->friction = 0;
    o->max_speed = GK89_FROM_INT(8);
    o->max_fall_speed = GK89_FROM_INT(16);
    o->acceleration = GK89_ONE;
    o->deceleration = GK89_ONE;
    o->jump_strength = GK89_FROM_INT(8);
    o->jump_sustain = 0;
    o->double_jump_enabled = 0;
    o->double_jump_left = 0;
    o->bounce_off_solids = 0;
    o->set_angle = 0;
    o->stepping = 0;
    o->distance_travelled = 0;
    o->grid_w = GK89_FROM_INT(16);
    o->grid_h = GK89_FROM_INT(16);
    o->grid_off_x = 0;
    o->grid_off_y = 0;
    o->grid_target_x = 0;
    o->grid_target_y = 0;
    o->tile_speed_x = GK89_FROM_INT(4);
    o->tile_speed_y = GK89_FROM_INT(4);
    o->fallthrough_ticks = 0;
    o->user_i0 = 0;
    o->user_i1 = 0;
    o->user_fx0 = 0;
    o->user_fx1 = 0;
    gk89_zero_contact(&o->contact);
    return id;
}

gk89_obj *gk89_world_get(gk89_world *w, int id)
{
    if (w == 0 || id < 0 || id >= w->count) {
        return 0;
    }
    if ((w->objects[id].flags & GK89_FLAG_ACTIVE) == 0u) {
        return 0;
    }
    return &w->objects[id];
}

const gk89_obj *gk89_world_get_const(const gk89_world *w, int id)
{
    if (w == 0 || id < 0 || id >= w->count) {
        return 0;
    }
    if ((w->objects[id].flags & GK89_FLAG_ACTIVE) == 0u) {
        return 0;
    }
    return &w->objects[id];
}

void gk89_world_remove(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_world_get(w, id);
    if (o != 0) {
        o->flags = 0u;
    }
}

void gk89_result_clear(gk89_result_list *list)
{
    int i;
    if (list == 0) {
        return;
    }
    list->count = 0;
    list->overflowed = 0;
    for (i = 0; i < GK89_MAX_RESULTS; ++i) {
        list->ids[i] = GK89_ID_NONE;
    }
}

int gk89_result_add(gk89_result_list *list, int id)
{
    if (list == 0) {
        return 0;
    }
    if (list->count >= GK89_MAX_RESULTS) {
        list->overflowed = 1;
        return 0;
    }
    list->ids[list->count] = id;
    list->count++;
    return 1;
}

void gk89_obj_set_rect(gk89_world *w, int id, gk89_fix x, gk89_fix y, gk89_fix rw, gk89_fix rh)
{
    gk89_obj *o;
    o = gk89_world_get(w, id);
    if (o == 0) {
        return;
    }
    o->prev_x = o->rect.x;
    o->prev_y = o->rect.y;
    o->rect.x = x;
    o->rect.y = y;
    o->rect.w = rw;
    o->rect.h = rh;
}

void gk89_obj_set_pos(gk89_world *w, int id, gk89_fix x, gk89_fix y)
{
    gk89_obj *o;
    o = gk89_world_get(w, id);
    if (o == 0) {
        return;
    }
    o->prev_x = o->rect.x;
    o->prev_y = o->rect.y;
    o->rect.x = x;
    o->rect.y = y;
}

void gk89_obj_set_vel(gk89_world *w, int id, gk89_fix vx, gk89_fix vy)
{
    gk89_obj *o;
    o = gk89_world_get(w, id);
    if (o == 0) {
        return;
    }
    o->vx = vx;
    o->vy = vy;
    o->speed = gk89_length_approx(vx, vy);
    o->direction = gk89_point_direction(0, 0, vx, vy);
}

void gk89_obj_add_vel(gk89_world *w, int id, gk89_fix vx, gk89_fix vy)
{
    gk89_obj *o;
    o = gk89_world_get(w, id);
    if (o == 0) {
        return;
    }
    gk89_obj_set_vel(w, id, o->vx + vx, o->vy + vy);
}

void gk89_obj_stop(gk89_world *w, int id)
{
    gk89_obj_set_vel(w, id, 0, 0);
}

void gk89_obj_set_flag(gk89_world *w, int id, unsigned int flag, int enabled)
{
    gk89_obj *o;
    o = gk89_world_get(w, id);
    if (o == 0) {
        return;
    }
    if (enabled) {
        o->flags |= flag;
    } else {
        o->flags &= ~flag;
    }
}

int gk89_obj_has_flag(const gk89_world *w, int id, unsigned int flag)
{
    const gk89_obj *o;
    o = gk89_world_get_const(w, id);
    if (o == 0) {
        return 0;
    }
    return (o->flags & flag) != 0u;
}

void gk89_obj_set_tags(gk89_world *w, int id, gk89_u32 tags)
{
    gk89_obj *o;
    o = gk89_world_get(w, id);
    if (o != 0) {
        o->tags = tags;
    }
}

void gk89_obj_add_tags(gk89_world *w, int id, gk89_u32 tags)
{
    gk89_obj *o;
    o = gk89_world_get(w, id);
    if (o != 0) {
        o->tags |= tags;
    }
}

void gk89_obj_clear_tags(gk89_world *w, int id, gk89_u32 tags)
{
    gk89_obj *o;
    o = gk89_world_get(w, id);
    if (o != 0) {
        o->tags &= ~tags;
    }
}

int gk89_obj_has_tags(const gk89_world *w, int id, gk89_u32 tags)
{
    const gk89_obj *o;
    o = gk89_world_get_const(w, id);
    if (o == 0) {
        return 0;
    }
    return (o->tags & tags) != 0ul;
}

void gk89_obj_set_type(gk89_world *w, int id, int type)
{
    gk89_obj *o;
    o = gk89_world_get(w, id);
    if (o != 0) {
        o->type = type;
    }
}

void gk89_obj_set_family(gk89_world *w, int id, int family)
{
    gk89_obj *o;
    o = gk89_world_get(w, id);
    if (o != 0) {
        o->family = family;
    }
}

void gk89_obj_set_layer(gk89_world *w, int id, int layer)
{
    gk89_obj *o;
    o = gk89_world_get(w, id);
    if (o != 0) {
        o->layer = layer;
    }
}

void gk89_obj_set_user_i(gk89_world *w, int id, int slot, int value)
{
    gk89_obj *o;
    o = gk89_world_get(w, id);
    if (o == 0) return;
    if (slot == 0) o->user_i0 = value;
    if (slot == 1) o->user_i1 = value;
}

void gk89_obj_set_user_fx(gk89_world *w, int id, int slot, gk89_fix value)
{
    gk89_obj *o;
    o = gk89_world_get(w, id);
    if (o == 0) return;
    if (slot == 0) o->user_fx0 = value;
    if (slot == 1) o->user_fx1 = value;
}

int gk89_obj_user_i(const gk89_world *w, int id, int slot)
{
    const gk89_obj *o;
    o = gk89_world_get_const(w, id);
    if (o == 0) return 0;
    if (slot == 0) return o->user_i0;
    if (slot == 1) return o->user_i1;
    return 0;
}

gk89_fix gk89_obj_user_fx(const gk89_world *w, int id, int slot)
{
    const gk89_obj *o;
    o = gk89_world_get_const(w, id);
    if (o == 0) return 0;
    if (slot == 0) return o->user_fx0;
    if (slot == 1) return o->user_fx1;
    return 0;
}

int gk89_rect_overlap(gk89_rect a, gk89_rect b)
{
    if (a.w <= 0 || a.h <= 0 || b.w <= 0 || b.h <= 0) {
        return 0;
    }
    if (a.x >= b.x + b.w) return 0;
    if (a.x + a.w <= b.x) return 0;
    if (a.y >= b.y + b.h) return 0;
    if (a.y + a.h <= b.y) return 0;
    return 1;
}

int gk89_point_in_rect(gk89_fix px, gk89_fix py, gk89_rect r)
{
    return (px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h);
}

int gk89_point_in_circle(gk89_fix px, gk89_fix py, gk89_fix cx, gk89_fix cy, gk89_fix radius)
{
    long dx;
    long dy;
    long rr;
    dx = (long)GK89_TO_INT(px - cx);
    dy = (long)GK89_TO_INT(py - cy);
    rr = (long)GK89_TO_INT(radius);
    return dx * dx + dy * dy <= rr * rr;
}

static long gk89_sign_area(gk89_fix px, gk89_fix py, gk89_fix ax, gk89_fix ay, gk89_fix bx, gk89_fix by)
{
    long pxi;
    long pyi;
    long axi;
    long ayi;
    long bxi;
    long byi;
    pxi = (long)GK89_TO_INT(px);
    pyi = (long)GK89_TO_INT(py);
    axi = (long)GK89_TO_INT(ax);
    ayi = (long)GK89_TO_INT(ay);
    bxi = (long)GK89_TO_INT(bx);
    byi = (long)GK89_TO_INT(by);
    return (pxi - bxi) * (ayi - byi) - (axi - bxi) * (pyi - byi);
}

int gk89_point_in_triangle(gk89_fix px, gk89_fix py, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, gk89_fix x3, gk89_fix y3)
{
    long d1;
    long d2;
    long d3;
    int has_neg;
    int has_pos;
    d1 = gk89_sign_area(px, py, x1, y1, x2, y2);
    d2 = gk89_sign_area(px, py, x2, y2, x3, y3);
    d3 = gk89_sign_area(px, py, x3, y3, x1, y1);
    has_neg = (d1 < 0) || (d2 < 0) || (d3 < 0);
    has_pos = (d1 > 0) || (d2 > 0) || (d3 > 0);
    return !(has_neg && has_pos);
}

int gk89_rectangle_in_rectangle(gk89_rect a, gk89_rect b)
{
    return gk89_rect_overlap(a, b);
}

int gk89_rectangle_in_circle(gk89_rect a, gk89_fix cx, gk89_fix cy, gk89_fix radius)
{
    gk89_fix closest_x;
    gk89_fix closest_y;
    closest_x = GK89_CLAMP(cx, a.x, a.x + a.w);
    closest_y = GK89_CLAMP(cy, a.y, a.y + a.h);
    return gk89_point_in_circle(closest_x, closest_y, cx, cy, radius);
}

int gk89_rectangle_in_triangle(gk89_rect a, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, gk89_fix x3, gk89_fix y3)
{
    if (gk89_point_in_triangle(a.x, a.y, x1, y1, x2, y2, x3, y3)) return 1;
    if (gk89_point_in_triangle(a.x + a.w, a.y, x1, y1, x2, y2, x3, y3)) return 1;
    if (gk89_point_in_triangle(a.x, a.y + a.h, x1, y1, x2, y2, x3, y3)) return 1;
    if (gk89_point_in_triangle(a.x + a.w, a.y + a.h, x1, y1, x2, y2, x3, y3)) return 1;
    return 0;
}

int gk89_match_target(const gk89_obj *obj, int self_id, int target)
{
    if (obj == 0) {
        return 0;
    }
    if (!gk89_is_active(obj)) {
        return 0;
    }
    if (obj->id == self_id) {
        return 0;
    }
    if (target == GK89_TARGET_ANY) {
        return 1;
    }
    if (target == GK89_TARGET_SOLID) {
        return (obj->flags & GK89_FLAG_SOLID) != 0u;
    }
    if (target == GK89_TARGET_JUMPTHRU) {
        return (obj->flags & GK89_FLAG_JUMPTHRU) != 0u;
    }
    if (target == GK89_TARGET_TRIGGER) {
        return (obj->flags & GK89_FLAG_TRIGGER) != 0u;
    }
    if (target == GK89_TARGET_SLOPE) {
        return (obj->flags & GK89_FLAG_SLOPE) != 0u;
    }
    return obj->type == target || obj->id == target;
}

int gk89_match_tag(const gk89_obj *obj, int self_id, gk89_u32 tags)
{
    if (obj == 0) {
        return 0;
    }
    if (!gk89_is_active(obj)) {
        return 0;
    }
    if (obj->id == self_id) {
        return 0;
    }
    return (obj->tags & tags) != 0ul;
}

int gk89_hit_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int target)
{
    gk89_obj *self;
    gk89_rect test;
    int i;
    self = gk89_world_get(w, self_id);
    if (self == 0) {
        return GK89_ID_NONE;
    }
    test = self->rect;
    test.x = x;
    test.y = y;
    for (i = 0; i < w->count; ++i) {
        if (gk89_match_target(&w->objects[i], self_id, target)) {
            if (gk89_rect_overlap(test, w->objects[i].rect)) {
                self->contact.last_hit_id = w->objects[i].id;
                return w->objects[i].id;
            }
        }
    }
    return GK89_ID_NONE;
}

int gk89_meet_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int target)
{
    return gk89_hit_at(w, self_id, x, y, target) != GK89_ID_NONE;
}

int gk89_hit_tag_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, gk89_u32 tags)
{
    gk89_obj *self;
    gk89_rect test;
    int i;
    self = gk89_world_get(w, self_id);
    if (self == 0) {
        return GK89_ID_NONE;
    }
    test = self->rect;
    test.x = x;
    test.y = y;
    for (i = 0; i < w->count; ++i) {
        if (gk89_match_tag(&w->objects[i], self_id, tags)) {
            if (gk89_rect_overlap(test, w->objects[i].rect)) {
                self->contact.last_hit_id = w->objects[i].id;
                return w->objects[i].id;
            }
        }
    }
    return GK89_ID_NONE;
}

int gk89_meet_tag_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, gk89_u32 tags)
{
    return gk89_hit_tag_at(w, self_id, x, y, tags) != GK89_ID_NONE;
}

int gk89_hit_rect(gk89_world *w, int self_id, gk89_rect r, int target)
{
    int i;
    if (w == 0) {
        return GK89_ID_NONE;
    }
    for (i = 0; i < w->count; ++i) {
        if (gk89_match_target(&w->objects[i], self_id, target)) {
            if (gk89_rect_overlap(r, w->objects[i].rect)) {
                return w->objects[i].id;
            }
        }
    }
    return GK89_ID_NONE;
}

int gk89_hit_rect_list(gk89_world *w, int self_id, gk89_rect r, int target, gk89_result_list *list)
{
    int i;
    int found;
    found = 0;
    gk89_result_clear(list);
    if (w == 0 || list == 0) {
        return 0;
    }
    for (i = 0; i < w->count; ++i) {
        if (gk89_match_target(&w->objects[i], self_id, target)) {
            if (gk89_rect_overlap(r, w->objects[i].rect)) {
                found = 1;
                gk89_result_add(list, w->objects[i].id);
            }
        }
    }
    return found;
}

int gk89_hit_point(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int target)
{
    int i;
    if (w == 0) {
        return GK89_ID_NONE;
    }
    for (i = 0; i < w->count; ++i) {
        if (gk89_match_target(&w->objects[i], self_id, target)) {
            if (gk89_point_in_rect(x, y, w->objects[i].rect)) {
                return w->objects[i].id;
            }
        }
    }
    return GK89_ID_NONE;
}

int gk89_hit_point_list(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int target, gk89_result_list *list)
{
    int i;
    int found;
    found = 0;
    gk89_result_clear(list);
    if (w == 0 || list == 0) {
        return 0;
    }
    for (i = 0; i < w->count; ++i) {
        if (gk89_match_target(&w->objects[i], self_id, target)) {
            if (gk89_point_in_rect(x, y, w->objects[i].rect)) {
                found = 1;
                gk89_result_add(list, w->objects[i].id);
            }
        }
    }
    return found;
}

int gk89_hit_circle(gk89_world *w, int self_id, gk89_fix cx, gk89_fix cy, gk89_fix radius, int target)
{
    int i;
    if (w == 0) {
        return GK89_ID_NONE;
    }
    for (i = 0; i < w->count; ++i) {
        if (gk89_match_target(&w->objects[i], self_id, target)) {
            if (gk89_rectangle_in_circle(w->objects[i].rect, cx, cy, radius)) {
                return w->objects[i].id;
            }
        }
    }
    return GK89_ID_NONE;
}

int gk89_hit_circle_list(gk89_world *w, int self_id, gk89_fix cx, gk89_fix cy, gk89_fix radius, int target, gk89_result_list *list)
{
    int i;
    int found;
    found = 0;
    gk89_result_clear(list);
    if (w == 0 || list == 0) {
        return 0;
    }
    for (i = 0; i < w->count; ++i) {
        if (gk89_match_target(&w->objects[i], self_id, target)) {
            if (gk89_rectangle_in_circle(w->objects[i].rect, cx, cy, radius)) {
                found = 1;
                gk89_result_add(list, w->objects[i].id);
            }
        }
    }
    return found;
}

int gk89_hit_line(gk89_world *w, int self_id, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int target)
{
    int steps;
    int i;
    gk89_fix dx;
    gk89_fix dy;
    gk89_fix x;
    gk89_fix y;
    int hit;
    dx = x2 - x1;
    dy = y2 - y1;
    steps = GK89_TO_INT(GK89_MAX(GK89_ABS(dx), GK89_ABS(dy)));
    if (steps < 1) {
        steps = 1;
    }
    if (steps > GK89_MAX_LINE_STEPS) {
        steps = GK89_MAX_LINE_STEPS;
    }
    for (i = 0; i <= steps; ++i) {
        x = x1 + (dx / steps) * i;
        y = y1 + (dy / steps) * i;
        hit = gk89_hit_point(w, self_id, x, y, target);
        if (hit != GK89_ID_NONE) {
            return hit;
        }
    }
    return GK89_ID_NONE;
}

int gk89_hit_line_list(gk89_world *w, int self_id, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int target, gk89_result_list *list)
{
    int steps;
    int i;
    gk89_fix dx;
    gk89_fix dy;
    gk89_fix x;
    gk89_fix y;
    int hit;
    int found;
    found = 0;
    gk89_result_clear(list);
    dx = x2 - x1;
    dy = y2 - y1;
    steps = GK89_TO_INT(GK89_MAX(GK89_ABS(dx), GK89_ABS(dy)));
    if (steps < 1) steps = 1;
    if (steps > GK89_MAX_LINE_STEPS) steps = GK89_MAX_LINE_STEPS;
    for (i = 0; i <= steps; ++i) {
        x = x1 + (dx / steps) * i;
        y = y1 + (dy / steps) * i;
        hit = gk89_hit_point(w, self_id, x, y, target);
        if (hit != GK89_ID_NONE) {
            found = 1;
            gk89_result_add(list, hit);
        }
    }
    return found;
}

int gk89_touch(gk89_world *w, int self_id, int target)
{
    gk89_obj *self;
    int i;
    self = gk89_world_get(w, self_id);
    if (self == 0) {
        return 0;
    }
    for (i = 0; i < w->count; ++i) {
        if (gk89_match_target(&w->objects[i], self_id, target)) {
            if (gk89_rect_overlap(self->rect, w->objects[i].rect)) {
                return 1;
            }
        }
    }
    return 0;
}

int gk89_touch_tag(gk89_world *w, int self_id, gk89_u32 tags)
{
    gk89_obj *self;
    int i;
    self = gk89_world_get(w, self_id);
    if (self == 0) {
        return 0;
    }
    for (i = 0; i < w->count; ++i) {
        if (gk89_match_tag(&w->objects[i], self_id, tags)) {
            if (gk89_rect_overlap(self->rect, w->objects[i].rect)) {
                return 1;
            }
        }
    }
    return 0;
}

void gk89_update_contacts(gk89_world *w, int self_id)
{
    gk89_obj *o;
    int floor_solid;
    int floor_jump;
    int ceiling;
    int wl;
    int wr;
    int slope;
    int old_floor;
    int old_moving;
    gk89_fix px;
    gk89_fix py;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    old_floor = o->contact.on_floor;
    old_moving = o->contact.is_moving;
    gk89_zero_contact(&o->contact);
    o->contact.was_on_floor = old_floor;
    o->contact.was_moving = old_moving;
    px = o->rect.x;
    py = o->rect.y;
    floor_solid = gk89_hit_at(w, self_id, px, py + GK89_ONE, GK89_TARGET_SOLID);
    floor_jump = (o->fallthrough_ticks > 0) ? GK89_ID_NONE : gk89_hit_at(w, self_id, px, py + GK89_ONE, GK89_TARGET_JUMPTHRU);
    ceiling = gk89_hit_at(w, self_id, px, py - GK89_ONE, GK89_TARGET_SOLID);
    wl = gk89_hit_at(w, self_id, px - GK89_ONE, py, GK89_TARGET_SOLID);
    wr = gk89_hit_at(w, self_id, px + GK89_ONE, py, GK89_TARGET_SOLID);
    slope = gk89_hit_at(w, self_id, px, py + GK89_ONE, GK89_TARGET_SLOPE);
    o->contact.floor_id = floor_solid != GK89_ID_NONE ? floor_solid : floor_jump;
    o->contact.ceiling_id = ceiling;
    o->contact.wall_left_id = wl;
    o->contact.wall_right_id = wr;
    o->contact.on_floor = o->contact.floor_id != GK89_ID_NONE;
    o->contact.touching_jumpthru = floor_jump != GK89_ID_NONE;
    o->contact.touching_solid = floor_solid != GK89_ID_NONE || ceiling != GK89_ID_NONE || wl != GK89_ID_NONE || wr != GK89_ID_NONE;
    o->contact.touching_slope = slope != GK89_ID_NONE;
    o->contact.under_ceiling = ceiling != GK89_ID_NONE;
    o->contact.by_wall_left = wl != GK89_ID_NONE;
    o->contact.by_wall_right = wr != GK89_ID_NONE;
    o->contact.by_wall = o->contact.by_wall_left || o->contact.by_wall_right;
    o->contact.touching_any = o->contact.on_floor || o->contact.under_ceiling || o->contact.by_wall;
    o->contact.is_moving = (o->vx != 0 || o->vy != 0);
    o->contact.is_rising = (o->vy < 0);
    o->contact.is_jumping = (o->vy < 0);
    o->contact.is_falling = (!o->contact.on_floor && o->vy > 0);
    o->contact.is_airborne = !o->contact.on_floor;
    o->contact.is_landing = (!old_floor && o->contact.on_floor);
    if (o->contact.on_floor) {
        o->contact.floor_nx = 0;
        o->contact.floor_ny = -GK89_ONE;
    }
    if (o->contact.by_wall_left) {
        o->contact.wall_nx = GK89_ONE;
        o->contact.wall_ny = 0;
    }
    if (o->contact.by_wall_right) {
        o->contact.wall_nx = -GK89_ONE;
        o->contact.wall_ny = 0;
    }
    if (!old_floor && o->contact.on_floor) {
        gk89_out_emit(&w->out, GK89_EVENT_LAND, self_id, o->contact.floor_id, o->rect.x, o->rect.y, 0, -GK89_ONE);
    }
    if (old_floor && !o->contact.on_floor) {
        gk89_out_emit(&w->out, GK89_EVENT_LEFT_FLOOR, self_id, GK89_ID_NONE, o->rect.x, o->rect.y, 0, 0);
    }
    if (!old_moving && o->contact.is_moving) {
        gk89_out_emit(&w->out, GK89_EVENT_MOVE, self_id, GK89_ID_NONE, o->rect.x, o->rect.y, 0, 0);
    }
    if (old_moving && !o->contact.is_moving) {
        gk89_out_emit(&w->out, GK89_EVENT_STOP, self_id, GK89_ID_NONE, o->rect.x, o->rect.y, 0, 0);
    }
}

void gk89_update_all_contacts(gk89_world *w)
{
    int i;
    if (w == 0) {
        return;
    }
    for (i = 0; i < w->count; ++i) {
        if (gk89_is_active(&w->objects[i])) {
            gk89_update_contacts(w, i);
        }
    }
}

int gk89_is_on_floor(gk89_world *w, int self_id) { gk89_update_contacts(w, self_id); return gk89_world_get(w, self_id) ? gk89_world_get(w, self_id)->contact.on_floor : 0; }
int gk89_is_by_wall(gk89_world *w, int self_id) { gk89_update_contacts(w, self_id); return gk89_world_get(w, self_id) ? gk89_world_get(w, self_id)->contact.by_wall : 0; }
int gk89_is_by_wall_left(gk89_world *w, int self_id) { gk89_update_contacts(w, self_id); return gk89_world_get(w, self_id) ? gk89_world_get(w, self_id)->contact.by_wall_left : 0; }
int gk89_is_by_wall_right(gk89_world *w, int self_id) { gk89_update_contacts(w, self_id); return gk89_world_get(w, self_id) ? gk89_world_get(w, self_id)->contact.by_wall_right : 0; }
int gk89_is_under_ceiling(gk89_world *w, int self_id) { gk89_update_contacts(w, self_id); return gk89_world_get(w, self_id) ? gk89_world_get(w, self_id)->contact.under_ceiling : 0; }
int gk89_is_moving(gk89_world *w, int self_id) { gk89_update_contacts(w, self_id); return gk89_world_get(w, self_id) ? gk89_world_get(w, self_id)->contact.is_moving : 0; }
int gk89_is_stopped(gk89_world *w, int self_id) { return !gk89_is_moving(w, self_id); }
int gk89_is_jumping(gk89_world *w, int self_id) { gk89_update_contacts(w, self_id); return gk89_world_get(w, self_id) ? gk89_world_get(w, self_id)->contact.is_jumping : 0; }
int gk89_is_falling(gk89_world *w, int self_id) { gk89_update_contacts(w, self_id); return gk89_world_get(w, self_id) ? gk89_world_get(w, self_id)->contact.is_falling : 0; }
int gk89_is_rising(gk89_world *w, int self_id) { gk89_update_contacts(w, self_id); return gk89_world_get(w, self_id) ? gk89_world_get(w, self_id)->contact.is_rising : 0; }
int gk89_is_airborne(gk89_world *w, int self_id) { gk89_update_contacts(w, self_id); return gk89_world_get(w, self_id) ? gk89_world_get(w, self_id)->contact.is_airborne : 0; }
int gk89_is_landing(gk89_world *w, int self_id) { gk89_update_contacts(w, self_id); return gk89_world_get(w, self_id) ? gk89_world_get(w, self_id)->contact.is_landing : 0; }
int gk89_is_on_jumpthru(gk89_world *w, int self_id) { gk89_update_contacts(w, self_id); return gk89_world_get(w, self_id) ? gk89_world_get(w, self_id)->contact.touching_jumpthru : 0; }
int gk89_is_on_slope(gk89_world *w, int self_id) { gk89_update_contacts(w, self_id); return gk89_world_get(w, self_id) ? gk89_world_get(w, self_id)->contact.touching_slope : 0; }

int gk89_can_move(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy)
{
    gk89_obj *o;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return 0;
    }
    return !gk89_meet_at(w, self_id, o->rect.x + dx, o->rect.y + dy, GK89_TARGET_SOLID);
}

int gk89_can_move_to(gk89_world *w, int self_id, gk89_fix x, gk89_fix y)
{
    return !gk89_meet_at(w, self_id, x, y, GK89_TARGET_SOLID);
}

int gk89_can_move_dir(gk89_world *w, int self_id, int dir, int pixels)
{
    gk89_fix dx;
    gk89_fix dy;
    gk89_dir_to_vec(dir, GK89_FROM_INT(pixels), &dx, &dy);
    return gk89_can_move(w, self_id, dx, dy);
}

void gk89_move(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy)
{
    gk89_obj *o;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    o->prev_x = o->rect.x;
    o->prev_y = o->rect.y;
    o->rect.x += dx;
    o->rect.y += dy;
    if (dx != 0 || dy != 0) {
        o->distance_travelled += gk89_length_approx(dx, dy);
    }
    gk89_update_contacts(w, self_id);
}

void gk89_move_to(gk89_world *w, int self_id, gk89_fix x, gk89_fix y)
{
    gk89_obj *o;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    o->prev_x = o->rect.x;
    o->prev_y = o->rect.y;
    o->rect.x = x;
    o->rect.y = y;
    gk89_update_contacts(w, self_id);
}

void gk89_move_slide_solid(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy)
{
    gk89_obj *o;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    if (!gk89_meet_at(w, self_id, o->rect.x + dx, o->rect.y, GK89_TARGET_SOLID)) {
        gk89_move(w, self_id, dx, 0);
    } else {
        o->vx = 0;
        gk89_out_emit(&w->out, GK89_EVENT_HIT_WALL, self_id, gk89_hit_at(w, self_id, o->rect.x + dx, o->rect.y, GK89_TARGET_SOLID), o->rect.x, o->rect.y, dx < 0 ? GK89_ONE : -GK89_ONE, 0);
    }
    if (!gk89_meet_at(w, self_id, o->rect.x, o->rect.y + dy, GK89_TARGET_SOLID)) {
        gk89_move(w, self_id, 0, dy);
    } else {
        if (dy < 0) {
            gk89_out_emit(&w->out, GK89_EVENT_HIT_CEILING, self_id, gk89_hit_at(w, self_id, o->rect.x, o->rect.y + dy, GK89_TARGET_SOLID), o->rect.x, o->rect.y, 0, GK89_ONE);
        }
        o->vy = 0;
    }
    gk89_update_contacts(w, self_id);
}

void gk89_move_contact_vec_solid(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy)
{
    gk89_obj *o;
    int sx;
    int sy;
    int steps;
    int i;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    sx = dx > 0 ? 1 : (dx < 0 ? -1 : 0);
    sy = dy > 0 ? 1 : (dy < 0 ? -1 : 0);
    steps = GK89_TO_INT(GK89_MAX(GK89_ABS(dx), GK89_ABS(dy)));
    if (steps < 1) {
        steps = 1;
    }
    for (i = 0; i < steps; ++i) {
        if (gk89_meet_at(w, self_id, o->rect.x + sx * GK89_ONE, o->rect.y + sy * GK89_ONE, GK89_TARGET_SOLID)) {
            break;
        }
        gk89_move(w, self_id, sx * GK89_ONE, sy * GK89_ONE);
    }
    gk89_update_contacts(w, self_id);
}

void gk89_move_contact_dir_solid(gk89_world *w, int self_id, int dir, int maxdist_pixels)
{
    gk89_fix dx;
    gk89_fix dy;
    int dist;
    dist = maxdist_pixels;
    if (dist <= 0) {
        dist = GK89_DEFAULT_CONTACT_DIST_PIXELS;
    }
    gk89_dir_to_vec(dir, GK89_FROM_INT(dist), &dx, &dy);
    gk89_move_contact_vec_solid(w, self_id, dx, dy);
}

void gk89_move_outside_dir_solid(gk89_world *w, int self_id, int dir, int maxdist_pixels)
{
    gk89_obj *o;
    gk89_fix sx;
    gk89_fix sy;
    int i;
    int dist;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    dist = maxdist_pixels;
    if (dist <= 0) {
        dist = GK89_DEFAULT_CONTACT_DIST_PIXELS;
    }
    gk89_dir_to_vec(dir, GK89_ONE, &sx, &sy);
    for (i = 0; i < dist; ++i) {
        if (!gk89_meet_at(w, self_id, o->rect.x, o->rect.y, GK89_TARGET_SOLID)) {
            break;
        }
        gk89_move(w, self_id, sx, sy);
    }
    gk89_update_contacts(w, self_id);
}

void gk89_move_pushout_solid(gk89_world *w, int self_id, int mode, int maxdist_pixels)
{
    gk89_obj *o;
    int d;
    gk89_fix x;
    gk89_fix y;
    int found;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    if (!gk89_meet_at(w, self_id, o->rect.x, o->rect.y, GK89_TARGET_SOLID)) {
        return;
    }
    found = 0;
    for (d = 1; d <= maxdist_pixels && !found; ++d) {
        x = o->rect.x;
        y = o->rect.y;
        if (mode == GK89_PUSH_UP || mode == GK89_PUSH_NEAREST) {
            if (!gk89_meet_at(w, self_id, x, y - GK89_FROM_INT(d), GK89_TARGET_SOLID)) { o->rect.y = y - GK89_FROM_INT(d); found = 1; break; }
        }
        if (mode == GK89_PUSH_DOWN || mode == GK89_PUSH_NEAREST) {
            if (!gk89_meet_at(w, self_id, x, y + GK89_FROM_INT(d), GK89_TARGET_SOLID)) { o->rect.y = y + GK89_FROM_INT(d); found = 1; break; }
        }
        if (mode == GK89_PUSH_LEFT || mode == GK89_PUSH_NEAREST) {
            if (!gk89_meet_at(w, self_id, x - GK89_FROM_INT(d), y, GK89_TARGET_SOLID)) { o->rect.x = x - GK89_FROM_INT(d); found = 1; break; }
        }
        if (mode == GK89_PUSH_RIGHT || mode == GK89_PUSH_NEAREST) {
            if (!gk89_meet_at(w, self_id, x + GK89_FROM_INT(d), y, GK89_TARGET_SOLID)) { o->rect.x = x + GK89_FROM_INT(d); found = 1; break; }
        }
    }
    gk89_update_contacts(w, self_id);
}

void gk89_move_bounce_solid(gk89_world *w, int self_id, int advanced)
{
    gk89_obj *o;
    int hx;
    int hy;
    (void)advanced;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    hx = gk89_meet_at(w, self_id, o->rect.x + o->vx, o->rect.y, GK89_TARGET_SOLID);
    hy = gk89_meet_at(w, self_id, o->rect.x, o->rect.y + o->vy, GK89_TARGET_SOLID);
    if (hx) {
        o->vx = -o->vx;
    }
    if (hy) {
        o->vy = -o->vy;
    }
    if (!gk89_meet_at(w, self_id, o->rect.x + o->vx, o->rect.y + o->vy, GK89_TARGET_SOLID)) {
        gk89_move(w, self_id, o->vx, o->vy);
    }
    gk89_update_contacts(w, self_id);
}

void gk89_move_and_collide(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy, int target)
{
    gk89_obj *o;
    int hit;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    hit = gk89_hit_at(w, self_id, o->rect.x + dx, o->rect.y + dy, target);
    if (hit == GK89_ID_NONE) {
        gk89_move(w, self_id, dx, dy);
    } else {
        o->contact.last_hit_id = hit;
        gk89_out_emit(&w->out, GK89_EVENT_COLLISION, self_id, hit, o->rect.x, o->rect.y, 0, 0);
    }
}

void gk89_move_snap(gk89_world *w, int self_id, gk89_fix hsnap, gk89_fix vsnap)
{
    gk89_obj *o;
    long x;
    long y;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    if (hsnap != 0) {
        x = (o->rect.x + hsnap / 2) / hsnap;
        o->rect.x = x * hsnap;
    }
    if (vsnap != 0) {
        y = (o->rect.y + vsnap / 2) / vsnap;
        o->rect.y = y * vsnap;
    }
}

int gk89_place_snapped(gk89_world *w, int self_id, gk89_fix hsnap, gk89_fix vsnap)
{
    gk89_obj *o;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return 0;
    }
    if (hsnap != 0 && (o->rect.x % hsnap) != 0) {
        return 0;
    }
    if (vsnap != 0 && (o->rect.y % vsnap) != 0) {
        return 0;
    }
    return 1;
}

void gk89_move_wrap(gk89_world *w, int self_id, int hor, int vert, gk89_fix margin, gk89_rect bounds)
{
    gk89_obj *o;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    if (hor) {
        if (o->rect.x > bounds.x + bounds.w + margin) o->rect.x = bounds.x - margin;
        if (o->rect.x + o->rect.w < bounds.x - margin) o->rect.x = bounds.x + bounds.w + margin;
    }
    if (vert) {
        if (o->rect.y > bounds.y + bounds.h + margin) o->rect.y = bounds.y - margin;
        if (o->rect.y + o->rect.h < bounds.y - margin) o->rect.y = bounds.y + bounds.h + margin;
    }
}

void gk89_move_random(gk89_world *w, int self_id, gk89_fix hsnap, gk89_fix vsnap, int cells_x, int cells_y)
{
    gk89_obj *o;
    int rx;
    int ry;
    if (w == 0) {
        return;
    }
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    w->rng = w->rng * 1103515245ul + 12345ul;
    rx = (int)((w->rng / 65536ul) % (gk89_u32)(cells_x > 0 ? cells_x : 1));
    w->rng = w->rng * 1103515245ul + 12345ul;
    ry = (int)((w->rng / 65536ul) % (gk89_u32)(cells_y > 0 ? cells_y : 1));
    o->rect.x = hsnap * rx;
    o->rect.y = vsnap * ry;
}

void gk89_motion_set(gk89_world *w, int self_id, int dir, gk89_fix speed)
{
    gk89_fix vx;
    gk89_fix vy;
    gk89_dir_to_vec(dir, speed, &vx, &vy);
    gk89_obj_set_vel(w, self_id, vx, vy);
}

void gk89_motion_add(gk89_world *w, int self_id, int dir, gk89_fix speed)
{
    gk89_fix vx;
    gk89_fix vy;
    gk89_dir_to_vec(dir, speed, &vx, &vy);
    gk89_obj_add_vel(w, self_id, vx, vy);
}

void gk89_dir_to_vec(int dir, gk89_fix magnitude, gk89_fix *out_x, gk89_fix *out_y)
{
    int d;
    gk89_fix diag;
    d = dir % 360;
    if (d < 0) d += 360;
    diag = (magnitude * 181L) / 256L;
    if (out_x == 0 || out_y == 0) {
        return;
    }
    if (d >= 338 || d < 23) { *out_x = magnitude; *out_y = 0; return; }
    if (d < 68) { *out_x = diag; *out_y = -diag; return; }
    if (d < 113) { *out_x = 0; *out_y = -magnitude; return; }
    if (d < 158) { *out_x = -diag; *out_y = -diag; return; }
    if (d < 203) { *out_x = -magnitude; *out_y = 0; return; }
    if (d < 248) { *out_x = -diag; *out_y = diag; return; }
    if (d < 293) { *out_x = 0; *out_y = magnitude; return; }
    *out_x = diag; *out_y = diag;
}

int gk89_point_direction(gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2)
{
    gk89_fix dx;
    gk89_fix dy;
    dx = x2 - x1;
    dy = y2 - y1;
    if (dx == 0 && dy == 0) return 0;
    if (dx > 0 && GK89_ABS(dy) <= dx / 2) return 0;
    if (dx > 0 && dy < 0) return 45;
    if (dy < 0 && GK89_ABS(dx) <= GK89_ABS(dy) / 2) return 90;
    if (dx < 0 && dy < 0) return 135;
    if (dx < 0 && GK89_ABS(dy) <= GK89_ABS(dx) / 2) return 180;
    if (dx < 0 && dy > 0) return 225;
    if (dy > 0 && GK89_ABS(dx) <= dy / 2) return 270;
    return 315;
}

gk89_fix gk89_length_approx(gk89_fix x, gk89_fix y)
{
    gk89_fix ax;
    gk89_fix ay;
    ax = GK89_ABS(x);
    ay = GK89_ABS(y);
    return GK89_MAX(ax, ay) + (GK89_MIN(ax, ay) / 2);
}

/* -------------------------------------------------------------------------
   v0.2 extension layer: generic selectors, raycasts, generic movement, step.
   ------------------------------------------------------------------------- */

int gk89_hit_list_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int target, gk89_result_list *list)
{
    gk89_obj *self;
    gk89_rect test;
    int i;
    int found;
    found = 0;
    gk89_result_clear(list);
    self = gk89_world_get(w, self_id);
    if (w == 0 || self == 0 || list == 0) {
        return 0;
    }
    test = self->rect;
    test.x = x;
    test.y = y;
    for (i = 0; i < w->count; ++i) {
        if (gk89_match_target(&w->objects[i], self_id, target)) {
            if (gk89_rect_overlap(test, w->objects[i].rect)) {
                found = 1;
                gk89_result_add(list, w->objects[i].id);
            }
        }
    }
    return found;
}

int gk89_hit_family_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int family)
{
    gk89_obj *self;
    gk89_rect test;
    int i;
    self = gk89_world_get(w, self_id);
    if (w == 0 || self == 0) {
        return GK89_ID_NONE;
    }
    test = self->rect;
    test.x = x;
    test.y = y;
    for (i = 0; i < w->count; ++i) {
        if (gk89_is_active(&w->objects[i]) && w->objects[i].id != self_id && w->objects[i].family == family) {
            if (gk89_rect_overlap(test, w->objects[i].rect)) {
                self->contact.last_hit_id = w->objects[i].id;
                return w->objects[i].id;
            }
        }
    }
    return GK89_ID_NONE;
}

int gk89_meet_family_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int family)
{
    return gk89_hit_family_at(w, self_id, x, y, family) != GK89_ID_NONE;
}

int gk89_hit_layer_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int layer)
{
    gk89_obj *self;
    gk89_rect test;
    int i;
    self = gk89_world_get(w, self_id);
    if (w == 0 || self == 0) {
        return GK89_ID_NONE;
    }
    test = self->rect;
    test.x = x;
    test.y = y;
    for (i = 0; i < w->count; ++i) {
        if (gk89_is_active(&w->objects[i]) && w->objects[i].id != self_id && w->objects[i].layer == layer) {
            if (gk89_rect_overlap(test, w->objects[i].rect)) {
                self->contact.last_hit_id = w->objects[i].id;
                return w->objects[i].id;
            }
        }
    }
    return GK89_ID_NONE;
}

int gk89_meet_layer_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int layer)
{
    return gk89_hit_layer_at(w, self_id, x, y, layer) != GK89_ID_NONE;
}

int gk89_meet_rect(gk89_world *w, int self_id, gk89_rect r, int target)
{
    return gk89_hit_rect(w, self_id, r, target) != GK89_ID_NONE;
}

int gk89_meet_point(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, int target)
{
    return gk89_hit_point(w, self_id, x, y, target) != GK89_ID_NONE;
}

int gk89_meet_circle(gk89_world *w, int self_id, gk89_fix cx, gk89_fix cy, gk89_fix radius, int target)
{
    return gk89_hit_circle(w, self_id, cx, cy, radius, target) != GK89_ID_NONE;
}

int gk89_meet_line(gk89_world *w, int self_id, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int target)
{
    return gk89_hit_line(w, self_id, x1, y1, x2, y2, target) != GK89_ID_NONE;
}

static void gk89_ray_zero(gk89_ray_hit *out)
{
    if (out == 0) {
        return;
    }
    out->hit = 0;
    out->id = GK89_ID_NONE;
    out->x = 0;
    out->y = 0;
    out->nx = 0;
    out->ny = 0;
    out->steps = 0;
}

static void gk89_ray_normal_from_rect(gk89_world *w, int id, gk89_fix x, gk89_fix y, gk89_fix *nx, gk89_fix *ny)
{
    gk89_obj *o;
    gk89_fix cx;
    gk89_fix cy;
    gk89_fix dx;
    gk89_fix dy;
    if (nx == 0 || ny == 0) {
        return;
    }
    *nx = 0;
    *ny = 0;
    o = gk89_world_get(w, id);
    if (o == 0) {
        return;
    }
    cx = o->rect.x + o->rect.w / 2;
    cy = o->rect.y + o->rect.h / 2;
    dx = x - cx;
    dy = y - cy;
    if (GK89_ABS(dx) * o->rect.h > GK89_ABS(dy) * o->rect.w) {
        *nx = dx < 0 ? -GK89_ONE : GK89_ONE;
        *ny = 0;
    } else {
        *nx = 0;
        *ny = dy < 0 ? -GK89_ONE : GK89_ONE;
    }
}

int gk89_ray_cast(gk89_world *w, int self_id, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, int target, gk89_ray_hit *out)
{
    int steps;
    int i;
    gk89_fix dx;
    gk89_fix dy;
    gk89_fix x;
    gk89_fix y;
    int hit;
    gk89_ray_zero(out);
    if (w == 0 || out == 0) {
        return 0;
    }
    dx = x2 - x1;
    dy = y2 - y1;
    steps = GK89_TO_INT(GK89_MAX(GK89_ABS(dx), GK89_ABS(dy)));
    if (steps < 1) steps = 1;
    if (steps > GK89_MAX_LINE_STEPS) steps = GK89_MAX_LINE_STEPS;
    for (i = 0; i <= steps; ++i) {
        x = x1 + (dx / steps) * i;
        y = y1 + (dy / steps) * i;
        hit = gk89_hit_point(w, self_id, x, y, target);
        if (hit != GK89_ID_NONE) {
            out->hit = 1;
            out->id = hit;
            out->x = x;
            out->y = y;
            out->steps = i;
            gk89_ray_normal_from_rect(w, hit, x, y, &out->nx, &out->ny);
            return 1;
        }
    }
    out->steps = steps;
    return 0;
}

int gk89_can_move_against(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy, int target)
{
    gk89_obj *o;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return 0;
    }
    return !gk89_meet_at(w, self_id, o->rect.x + dx, o->rect.y + dy, target);
}

void gk89_move_slide(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy, int target)
{
    gk89_obj *o;
    int hit;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    if (!gk89_meet_at(w, self_id, o->rect.x + dx, o->rect.y, target)) {
        gk89_move(w, self_id, dx, 0);
    } else {
        hit = gk89_hit_at(w, self_id, o->rect.x + dx, o->rect.y, target);
        o->vx = 0;
        o->contact.last_hit_id = hit;
        gk89_out_emit(&w->out, GK89_EVENT_HIT_WALL, self_id, hit, o->rect.x, o->rect.y, dx < 0 ? GK89_ONE : -GK89_ONE, 0);
    }
    if (!gk89_meet_at(w, self_id, o->rect.x, o->rect.y + dy, target)) {
        gk89_move(w, self_id, 0, dy);
    } else {
        hit = gk89_hit_at(w, self_id, o->rect.x, o->rect.y + dy, target);
        o->contact.last_hit_id = hit;
        if (dy < 0) {
            gk89_out_emit(&w->out, GK89_EVENT_HIT_CEILING, self_id, hit, o->rect.x, o->rect.y, 0, GK89_ONE);
        } else if (dy > 0) {
            gk89_out_emit(&w->out, GK89_EVENT_BLOCKED, self_id, hit, o->rect.x, o->rect.y, 0, -GK89_ONE);
        }
        o->vy = 0;
    }
    gk89_update_contacts(w, self_id);
}

void gk89_move_contact_vec(gk89_world *w, int self_id, gk89_fix dx, gk89_fix dy, int target)
{
    gk89_obj *o;
    int sx;
    int sy;
    int steps;
    int i;
    int hit;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    sx = dx > 0 ? 1 : (dx < 0 ? -1 : 0);
    sy = dy > 0 ? 1 : (dy < 0 ? -1 : 0);
    steps = GK89_TO_INT(GK89_MAX(GK89_ABS(dx), GK89_ABS(dy)));
    if (steps < 1) steps = 1;
    for (i = 0; i < steps; ++i) {
        hit = gk89_hit_at(w, self_id, o->rect.x + sx * GK89_ONE, o->rect.y + sy * GK89_ONE, target);
        if (hit != GK89_ID_NONE) {
            o->contact.last_hit_id = hit;
            gk89_out_emit(&w->out, GK89_EVENT_COLLISION, self_id, hit, o->rect.x, o->rect.y, -sx * GK89_ONE, -sy * GK89_ONE);
            break;
        }
        gk89_move(w, self_id, sx * GK89_ONE, sy * GK89_ONE);
    }
    gk89_update_contacts(w, self_id);
}

void gk89_move_contact_dir(gk89_world *w, int self_id, int dir, int maxdist_pixels, int target)
{
    gk89_fix dx;
    gk89_fix dy;
    int dist;
    dist = maxdist_pixels;
    if (dist <= 0) {
        dist = GK89_DEFAULT_CONTACT_DIST_PIXELS;
    }
    gk89_dir_to_vec(dir, GK89_FROM_INT(dist), &dx, &dy);
    gk89_move_contact_vec(w, self_id, dx, dy, target);
}

void gk89_move_outside_dir(gk89_world *w, int self_id, int dir, int maxdist_pixels, int target)
{
    gk89_obj *o;
    gk89_fix sx;
    gk89_fix sy;
    int i;
    int dist;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    dist = maxdist_pixels;
    if (dist <= 0) {
        dist = GK89_DEFAULT_CONTACT_DIST_PIXELS;
    }
    gk89_dir_to_vec(dir, GK89_ONE, &sx, &sy);
    for (i = 0; i < dist; ++i) {
        if (!gk89_meet_at(w, self_id, o->rect.x, o->rect.y, target)) {
            break;
        }
        gk89_move(w, self_id, sx, sy);
    }
    gk89_update_contacts(w, self_id);
}

void gk89_move_pushout(gk89_world *w, int self_id, int mode, int maxdist_pixels, int target)
{
    gk89_obj *o;
    int d;
    gk89_fix x;
    gk89_fix y;
    int found;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    if (!gk89_meet_at(w, self_id, o->rect.x, o->rect.y, target)) {
        return;
    }
    found = 0;
    for (d = 1; d <= maxdist_pixels && !found; ++d) {
        x = o->rect.x;
        y = o->rect.y;
        if (mode == GK89_PUSH_UP || mode == GK89_PUSH_NEAREST) {
            if (!gk89_meet_at(w, self_id, x, y - GK89_FROM_INT(d), target)) { o->rect.y = y - GK89_FROM_INT(d); found = 1; break; }
        }
        if (mode == GK89_PUSH_DOWN || mode == GK89_PUSH_NEAREST) {
            if (!gk89_meet_at(w, self_id, x, y + GK89_FROM_INT(d), target)) { o->rect.y = y + GK89_FROM_INT(d); found = 1; break; }
        }
        if (mode == GK89_PUSH_LEFT || mode == GK89_PUSH_NEAREST) {
            if (!gk89_meet_at(w, self_id, x - GK89_FROM_INT(d), y, target)) { o->rect.x = x - GK89_FROM_INT(d); found = 1; break; }
        }
        if (mode == GK89_PUSH_RIGHT || mode == GK89_PUSH_NEAREST) {
            if (!gk89_meet_at(w, self_id, x + GK89_FROM_INT(d), y, target)) { o->rect.x = x + GK89_FROM_INT(d); found = 1; break; }
        }
    }
    if (found) {
        gk89_out_emit(&w->out, GK89_EVENT_PUSHOUT, self_id, GK89_ID_NONE, o->rect.x, o->rect.y, 0, 0);
    }
    gk89_update_contacts(w, self_id);
}

void gk89_move_bounce(gk89_world *w, int self_id, int target, int advanced)
{
    gk89_obj *o;
    int hx;
    int hy;
    int hit;
    (void)advanced;
    o = gk89_world_get(w, self_id);
    if (o == 0) {
        return;
    }
    hx = gk89_meet_at(w, self_id, o->rect.x + o->vx, o->rect.y, target);
    hy = gk89_meet_at(w, self_id, o->rect.x, o->rect.y + o->vy, target);
    if (hx) {
        hit = gk89_hit_at(w, self_id, o->rect.x + o->vx, o->rect.y, target);
        o->vx = -o->vx;
        gk89_out_emit(&w->out, GK89_EVENT_BOUNCE, self_id, hit, o->rect.x, o->rect.y, o->vx < 0 ? -GK89_ONE : GK89_ONE, 0);
    }
    if (hy) {
        hit = gk89_hit_at(w, self_id, o->rect.x, o->rect.y + o->vy, target);
        o->vy = -o->vy;
        gk89_out_emit(&w->out, GK89_EVENT_BOUNCE, self_id, hit, o->rect.x, o->rect.y, 0, o->vy < 0 ? -GK89_ONE : GK89_ONE);
    }
    if (!gk89_meet_at(w, self_id, o->rect.x + o->vx, o->rect.y + o->vy, target)) {
        gk89_move(w, self_id, o->vx, o->vy);
    }
    gk89_update_contacts(w, self_id);
}

void gk89_obj_tick_fallthrough(gk89_world *w, int self_id)
{
    gk89_obj *o;
    o = gk89_world_get(w, self_id);
    if (o != 0 && o->fallthrough_ticks > 0) {
        o->fallthrough_ticks--;
    }
}

static void gk89_apply_friction_axis(gk89_fix *v, gk89_fix amount)
{
    if (v == 0 || amount <= 0) {
        return;
    }
    if (*v > 0) {
        *v = (*v > amount) ? (*v - amount) : 0;
    } else if (*v < 0) {
        *v = (-*v > amount) ? (*v + amount) : 0;
    }
}

void gk89_world_step(gk89_world *w, gk89_fix dt)
{
    int i;
    gk89_obj *o;
    gk89_fix gx;
    gk89_fix gy;
    gk89_fix dv;
    gk89_fix dx;
    gk89_fix dy;
    gk89_fix old_x;
    gk89_fix old_y;
    if (w == 0) {
        return;
    }
    if (dt <= 0) {
        dt = GK89_ONE;
    }
    gk89_out_clear(&w->out);
    for (i = 0; i < w->count; ++i) {
        o = &w->objects[i];
        if (!gk89_is_active(o)) {
            continue;
        }
        if (o->fallthrough_ticks > 0) {
            o->fallthrough_ticks--;
        }
        old_x = o->rect.x;
        old_y = o->rect.y;
        if (o->gravity != 0) {
            dv = gk89_fix_mul(o->gravity, dt);
            gk89_dir_to_vec(o->gravity_direction, dv, &gx, &gy);
            o->vx += gx;
            o->vy += gy;
        }
        if (o->ax != 0) {
            o->vx += gk89_fix_mul(o->ax, dt);
        }
        if (o->ay != 0) {
            o->vy += gk89_fix_mul(o->ay, dt);
        }
        if (o->friction > 0) {
            dv = gk89_fix_mul(o->friction, dt);
            gk89_apply_friction_axis(&o->vx, dv);
            gk89_apply_friction_axis(&o->vy, dv);
        }
        if (o->max_speed > 0) {
            o->vx = GK89_CLAMP(o->vx, -o->max_speed, o->max_speed);
        }
        if (o->max_fall_speed > 0) {
            o->vy = GK89_CLAMP(o->vy, -o->max_fall_speed, o->max_fall_speed);
        }
        o->speed = gk89_length_approx(o->vx, o->vy);
        o->direction = gk89_point_direction(0, 0, o->vx, o->vy);
        dx = gk89_fix_mul(o->vx, dt);
        dy = gk89_fix_mul(o->vy, dt);
        if (dx != 0 || dy != 0) {
            if (o->bounce_off_solids) {
                gk89_move_bounce(w, o->id, GK89_TARGET_SOLID, 1);
            } else if ((o->flags & GK89_FLAG_SOLID) == 0u) {
                gk89_move_slide(w, o->id, dx, dy, GK89_TARGET_SOLID);
            } else {
                gk89_move(w, o->id, dx, dy);
            }
        } else {
            gk89_update_contacts(w, o->id);
        }
        if (o->stepping) {
            gk89_out_emit(&w->out, GK89_EVENT_STEP, o->id, GK89_ID_NONE, o->rect.x, o->rect.y, 0, 0);
            if (o->rect.x != old_x) {
                gk89_out_emit(&w->out, GK89_EVENT_HSTEP, o->id, GK89_ID_NONE, o->rect.x, o->rect.y, 0, 0);
            }
            if (o->rect.y != old_y) {
                gk89_out_emit(&w->out, GK89_EVENT_VSTEP, o->id, GK89_ID_NONE, o->rect.x, o->rect.y, 0, 0);
            }
        }
    }
}
