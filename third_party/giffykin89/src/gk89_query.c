#include "gk89_query.h"

void gk89_filter_any(gk89_filter *f)
{
    if (f == 0) {
        return;
    }
    f->use = GK89_Q_ACTIVE | GK89_Q_ENABLED | GK89_Q_EXCLUDE_SELF;
    f->type = 0;
    f->family = 0;
    f->layer = 0;
    f->tags = 0ul;
    f->flags = 0u;
}

void gk89_filter_type(gk89_filter *f, int type)
{
    if (f == 0) return;
    f->type = type;
    f->use |= GK89_Q_TYPE;
}

void gk89_filter_family(gk89_filter *f, int family)
{
    if (f == 0) return;
    f->family = family;
    f->use |= GK89_Q_FAMILY;
}

void gk89_filter_layer(gk89_filter *f, int layer)
{
    if (f == 0) return;
    f->layer = layer;
    f->use |= GK89_Q_LAYER;
}

void gk89_filter_tag_any(gk89_filter *f, gk89_u32 tags)
{
    if (f == 0) return;
    f->tags = tags;
    f->use &= ~GK89_Q_TAG_ALL;
    f->use |= GK89_Q_TAG_ANY;
}

void gk89_filter_tag_all(gk89_filter *f, gk89_u32 tags)
{
    if (f == 0) return;
    f->tags = tags;
    f->use &= ~GK89_Q_TAG_ANY;
    f->use |= GK89_Q_TAG_ALL;
}

void gk89_filter_flag_any(gk89_filter *f, unsigned int flags)
{
    if (f == 0) return;
    f->flags = flags;
    f->use &= ~GK89_Q_FLAG_ALL;
    f->use |= GK89_Q_FLAG_ANY;
}

void gk89_filter_flag_all(gk89_filter *f, unsigned int flags)
{
    if (f == 0) return;
    f->flags = flags;
    f->use &= ~GK89_Q_FLAG_ANY;
    f->use |= GK89_Q_FLAG_ALL;
}

void gk89_filter_exclude_self(gk89_filter *f, int enabled)
{
    if (f == 0) return;
    if (enabled) f->use |= GK89_Q_EXCLUDE_SELF;
    else f->use &= ~GK89_Q_EXCLUDE_SELF;
}

void gk89_filter_enabled_only(gk89_filter *f, int enabled)
{
    if (f == 0) return;
    if (enabled) f->use |= GK89_Q_ENABLED;
    else f->use &= ~GK89_Q_ENABLED;
}

int gk89_filter_match(const gk89_world *w, int self_id, int object_id, const gk89_filter *f)
{
    const gk89_obj *o;
    unsigned int use;
    if (w == 0 || f == 0) {
        return 0;
    }
    o = gk89_world_get_const(w, object_id);
    if (o == 0) {
        return 0;
    }
    use = f->use;
    if ((use & GK89_Q_EXCLUDE_SELF) != 0u && object_id == self_id) return 0;
    if ((use & GK89_Q_ACTIVE) != 0u && (o->flags & GK89_FLAG_ACTIVE) == 0u) return 0;
    if ((use & GK89_Q_ENABLED) != 0u && (o->flags & GK89_FLAG_ENABLED) == 0u) return 0;
    if ((use & GK89_Q_TYPE) != 0u && o->type != f->type) return 0;
    if ((use & GK89_Q_FAMILY) != 0u && o->family != f->family) return 0;
    if ((use & GK89_Q_LAYER) != 0u && o->layer != f->layer) return 0;
    if ((use & GK89_Q_TAG_ANY) != 0u && (o->tags & f->tags) == 0ul) return 0;
    if ((use & GK89_Q_TAG_ALL) != 0u && (o->tags & f->tags) != f->tags) return 0;
    if ((use & GK89_Q_FLAG_ANY) != 0u && (o->flags & f->flags) == 0u) return 0;
    if ((use & GK89_Q_FLAG_ALL) != 0u && (o->flags & f->flags) != f->flags) return 0;
    return 1;
}

int gk89_query_hit_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, const gk89_filter *f)
{
    gk89_obj *self;
    gk89_rect test;
    int i;
    self = gk89_world_get(w, self_id);
    if (w == 0 || self == 0 || f == 0) {
        return GK89_ID_NONE;
    }
    test = self->rect;
    test.x = x;
    test.y = y;
    for (i = 0; i < w->count; ++i) {
        if (gk89_filter_match(w, self_id, i, f)) {
            if (gk89_rect_overlap(test, w->objects[i].rect)) {
                self->contact.last_hit_id = i;
                return i;
            }
        }
    }
    return GK89_ID_NONE;
}

int gk89_query_meet_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, const gk89_filter *f)
{
    return gk89_query_hit_at(w, self_id, x, y, f) != GK89_ID_NONE;
}

int gk89_query_hit_rect(gk89_world *w, int self_id, gk89_rect r, const gk89_filter *f)
{
    int i;
    if (w == 0 || f == 0) {
        return GK89_ID_NONE;
    }
    for (i = 0; i < w->count; ++i) {
        if (gk89_filter_match(w, self_id, i, f)) {
            if (gk89_rect_overlap(r, w->objects[i].rect)) {
                return i;
            }
        }
    }
    return GK89_ID_NONE;
}

int gk89_query_hit_list_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, const gk89_filter *f, gk89_result_list *list)
{
    gk89_obj *self;
    gk89_rect test;
    int found;
    int i;
    found = 0;
    gk89_result_clear(list);
    self = gk89_world_get(w, self_id);
    if (w == 0 || self == 0 || f == 0 || list == 0) {
        return 0;
    }
    test = self->rect;
    test.x = x;
    test.y = y;
    for (i = 0; i < w->count; ++i) {
        if (gk89_filter_match(w, self_id, i, f)) {
            if (gk89_rect_overlap(test, w->objects[i].rect)) {
                found = 1;
                gk89_result_add(list, i);
            }
        }
    }
    return found;
}

int gk89_query_hit_rect_list(gk89_world *w, int self_id, gk89_rect r, const gk89_filter *f, gk89_result_list *list)
{
    int found;
    int i;
    found = 0;
    gk89_result_clear(list);
    if (w == 0 || f == 0 || list == 0) {
        return 0;
    }
    for (i = 0; i < w->count; ++i) {
        if (gk89_filter_match(w, self_id, i, f)) {
            if (gk89_rect_overlap(r, w->objects[i].rect)) {
                found = 1;
                gk89_result_add(list, i);
            }
        }
    }
    return found;
}
