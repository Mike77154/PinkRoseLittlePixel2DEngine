#include "gk89_vars.h"

static gk89_obj *gk89_vget(gk89_world *w, int id)
{
    return gk89_world_get(w, id);
}

gk89_fix gk89_x(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->rect.x;
}

gk89_fix gk89_y(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->rect.y;
}

gk89_fix gk89_xprevious(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->prev_x;
}

gk89_fix gk89_yprevious(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->prev_y;
}

gk89_fix gk89_xstart(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->start_x;
}

gk89_fix gk89_ystart(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->start_y;
}

gk89_fix gk89_width(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->rect.w;
}

gk89_fix gk89_height(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->rect.h;
}

gk89_fix gk89_bbox_left(gk89_world *w, int id) { return gk89_x(w, id); }
gk89_fix gk89_bbox_top(gk89_world *w, int id) { return gk89_y(w, id); }
gk89_fix gk89_bbox_right(gk89_world *w, int id) { return gk89_x(w, id) + gk89_width(w, id); }
gk89_fix gk89_bbox_bottom(gk89_world *w, int id) { return gk89_y(w, id) + gk89_height(w, id); }

gk89_fix gk89_hspeed(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->vx;
}

gk89_fix gk89_vspeed(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->vy;
}

gk89_fix gk89_speed(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->speed;
}

int gk89_direction(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->direction;
}

gk89_fix gk89_gravity(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->gravity;
}

int gk89_gravity_direction(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 270 : o->gravity_direction;
}

gk89_fix gk89_friction(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->friction;
}

int gk89_solid(gk89_world *w, int id)
{
    return gk89_obj_has_flag(w, id, GK89_FLAG_SOLID);
}

int gk89_enabled(gk89_world *w, int id)
{
    return gk89_obj_has_flag(w, id, GK89_FLAG_ENABLED);
}

void gk89_x_set(gk89_world *w, int id, gk89_fix v)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    if (o != 0) gk89_obj_set_pos(w, id, v, o->rect.y);
}

void gk89_y_set(gk89_world *w, int id, gk89_fix v)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    if (o != 0) gk89_obj_set_pos(w, id, o->rect.x, v);
}

void gk89_xy_set(gk89_world *w, int id, gk89_fix x, gk89_fix y)
{
    gk89_obj_set_pos(w, id, x, y);
}

void gk89_size_set(gk89_world *w, int id, gk89_fix width, gk89_fix height)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    if (o == 0) return;
    gk89_obj_set_rect(w, id, o->rect.x, o->rect.y, width, height);
}

void gk89_hspeed_set(gk89_world *w, int id, gk89_fix v)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    if (o != 0) gk89_obj_set_vel(w, id, v, o->vy);
}

void gk89_vspeed_set(gk89_world *w, int id, gk89_fix v)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    if (o != 0) gk89_obj_set_vel(w, id, o->vx, v);
}

void gk89_speed_set(gk89_world *w, int id, gk89_fix v)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    if (o == 0) return;
    gk89_motion_set(w, id, o->direction, v);
}

void gk89_speed_add(gk89_world *w, int id, gk89_fix v)
{
    gk89_speed_set(w, id, gk89_speed(w, id) + v);
}

void gk89_direction_set(gk89_world *w, int id, int dir)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    if (o == 0) return;
    gk89_motion_set(w, id, dir, o->speed);
}

void gk89_gravity_set(gk89_world *w, int id, gk89_fix v)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    if (o != 0) o->gravity = v;
}

void gk89_gravity_direction_set(gk89_world *w, int id, int dir)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    if (o != 0) o->gravity_direction = dir;
}

void gk89_friction_set(gk89_world *w, int id, gk89_fix v)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    if (o != 0) o->friction = v;
}

void gk89_solid_set(gk89_world *w, int id, int enabled)
{
    gk89_obj_set_flag(w, id, GK89_FLAG_SOLID, enabled);
}

void gk89_enabled_set(gk89_world *w, int id, int enabled)
{
    gk89_obj_set_flag(w, id, GK89_FLAG_ENABLED, enabled);
}

void gk89_family_set(gk89_world *w, int id, int family)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    if (o != 0) o->family = family;
}

void gk89_layer_set(gk89_world *w, int id, int layer)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    if (o != 0) o->layer = layer;
}

int gk89_family(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->family;
}

int gk89_layer(gk89_world *w, int id)
{
    gk89_obj *o;
    o = gk89_vget(w, id);
    return o == 0 ? 0 : o->layer;
}
