#include "hbx.h"

#include <string.h>

#define HBX_OVERFLOW_EVENTS 1U
#define HBX_OVERFLOW_PAIRS  2U
#define HBX_OVERFLOW_MEMOS  4U

#define HBX_INDEX_FROM_HANDLE(h) ((hbx_i32)(((h) & 0xFFFFU) - 1U))
#define HBX_GEN_FROM_HANDLE(h)   ((hbx_u16)(((h) >> 16) & 0xFFFFU))
#define HBX_MAKE_HANDLE(i,g)     ((hbx_handle)((((hbx_u32)(g)) << 16) | ((hbx_u32)((i) + 1))))

static hbx_fix hbx_fix_min(hbx_fix a, hbx_fix b)
{
    return (a < b) ? a : b;
}

static void hbx_rect_normalize(hbx_rect *r)
{
    hbx_fix t;
    if (r->min_x > r->max_x)
    {
        t = r->min_x;
        r->min_x = r->max_x;
        r->max_x = t;
    }
    if (r->min_y > r->max_y)
    {
        t = r->min_y;
        r->min_y = r->max_y;
        r->max_y = t;
    }
}

static hbx_u32 hbx_uabs32(hbx_i32 v)
{
    hbx_u32 u;
    u = (hbx_u32)v;
    if (v < 0)
    {
        u = ~u + 1U;
    }
    return u;
}

hbx_fix hbx_fix_from_int(int v)
{
    return (hbx_fix)(v << HBX_FIX_SHIFT);
}

int hbx_fix_to_int_floor(hbx_fix v)
{
    return (int)(v >> HBX_FIX_SHIFT);
}

hbx_fix hbx_fix_mul(hbx_fix a, hbx_fix b)
{
    hbx_u32 ua;
    hbx_u32 ub;
    hbx_u32 ah;
    hbx_u32 al;
    hbx_u32 bh;
    hbx_u32 bl;
    hbx_u32 low;
    hbx_i32 mid1;
    hbx_i32 mid2;
    hbx_i32 high;
    hbx_i32 out;
    int neg;

    if (a == 0 || b == 0)
    {
        return 0;
    }

    neg = 0;
    if (a < 0)
    {
        ua = hbx_uabs32(a);
        neg = !neg;
    }
    else
    {
        ua = (hbx_u32)a;
    }

    if (b < 0)
    {
        ub = hbx_uabs32(b);
        neg = !neg;
    }
    else
    {
        ub = (hbx_u32)b;
    }

    ah = ua >> 16;
    al = ua & 0xFFFFU;
    bh = ub >> 16;
    bl = ub & 0xFFFFU;

    low = (al * bl) >> 16;
    mid1 = (hbx_i32)(ah * bl);
    mid2 = (hbx_i32)(al * bh);
    high = (hbx_i32)(ah * bh);

    out = (hbx_i32)((high << 16) + mid1 + mid2 + (hbx_i32)low);

    return neg ? (hbx_fix)(-out) : (hbx_fix)out;
}

static void hbx_event_push(hbx_world *w, const hbx_event *e)
{
    if (w->event_count >= (hbx_u16)HBX_MAX_EVENTS)
    {
        w->overflow_flags |= HBX_OVERFLOW_EVENTS;
        return;
    }
    w->events[w->event_count] = *e;
    ++w->event_count;
}

static hbx_body *hbx_body_mut(hbx_world *w, hbx_handle body)
{
    hbx_i32 idx;
    hbx_u16 gen;
    idx = HBX_INDEX_FROM_HANDLE(body);
    gen = HBX_GEN_FROM_HANDLE(body);
    if (idx < 0 || idx >= HBX_MAX_BODIES)
    {
        return 0;
    }
    if (!w->bodies[idx].used || w->bodies[idx].generation != gen)
    {
        return 0;
    }
    return &w->bodies[idx];
}

static const hbx_body *hbx_body_const(const hbx_world *w, hbx_handle body)
{
    hbx_i32 idx;
    hbx_u16 gen;
    idx = HBX_INDEX_FROM_HANDLE(body);
    gen = HBX_GEN_FROM_HANDLE(body);
    if (idx < 0 || idx >= HBX_MAX_BODIES)
    {
        return 0;
    }
    if (!w->bodies[idx].used || w->bodies[idx].generation != gen)
    {
        return 0;
    }
    return &w->bodies[idx];
}

static hbx_box *hbx_box_mut(hbx_world *w, hbx_handle box)
{
    hbx_i32 idx;
    hbx_u16 gen;
    idx = HBX_INDEX_FROM_HANDLE(box);
    gen = HBX_GEN_FROM_HANDLE(box);
    if (idx < 0 || idx >= HBX_MAX_BOXES)
    {
        return 0;
    }
    if (!w->boxes[idx].used || w->boxes[idx].generation != gen)
    {
        return 0;
    }
    return &w->boxes[idx];
}

static const hbx_box *hbx_box_const(const hbx_world *w, hbx_handle box)
{
    hbx_i32 idx;
    hbx_u16 gen;
    idx = HBX_INDEX_FROM_HANDLE(box);
    gen = HBX_GEN_FROM_HANDLE(box);
    if (idx < 0 || idx >= HBX_MAX_BOXES)
    {
        return 0;
    }
    if (!w->boxes[idx].used || w->boxes[idx].generation != gen)
    {
        return 0;
    }
    return &w->boxes[idx];
}

static hbx_handle hbx_body_handle_from_index(const hbx_world *w, int index)
{
    return HBX_MAKE_HANDLE(index, w->bodies[index].generation);
}

static hbx_handle hbx_box_handle_from_index(const hbx_world *w, int index)
{
    return HBX_MAKE_HANDLE(index, w->boxes[index].generation);
}

static int hbx_build_world_rect(
    const hbx_world *w,
    hbx_handle body_id,
    hbx_handle box_id,
    const hbx_rect *local_rect,
    hbx_rect *out_world_rect)
{
    const hbx_body *b;
    hbx_pose p;
    hbx_fix sx;
    hbx_fix sy;
    hbx_i8 face_x;
    hbx_i8 face_y;

    b = hbx_body_const(w, body_id);
    if (!b)
    {
        return 0;
    }

    if (w->desc.world_rect_fn != 0 && !(b->flags & HBX_BODYF_USE_INTERNAL))
    {
        return w->desc.world_rect_fn(
            w->desc.world_rect_user,
            w,
            body_id,
            box_id,
            local_rect,
            out_world_rect);
    }

    p = b->pose;
    sx = (p.sx == 0) ? HBX_FIX_ONE : p.sx;
    sy = (p.sy == 0) ? HBX_FIX_ONE : p.sy;
    face_x = (p.face_x == 0) ? 1 : p.face_x;
    face_y = (p.face_y == 0) ? 1 : p.face_y;

    if (face_x >= 0)
    {
        out_world_rect->min_x = p.x + hbx_fix_mul(local_rect->min_x, sx);
        out_world_rect->max_x = p.x + hbx_fix_mul(local_rect->max_x, sx);
    }
    else
    {
        out_world_rect->min_x = p.x - hbx_fix_mul(local_rect->max_x, sx);
        out_world_rect->max_x = p.x - hbx_fix_mul(local_rect->min_x, sx);
    }

    if (face_y >= 0)
    {
        out_world_rect->min_y = p.y + hbx_fix_mul(local_rect->min_y, sy);
        out_world_rect->max_y = p.y + hbx_fix_mul(local_rect->max_y, sy);
    }
    else
    {
        out_world_rect->min_y = p.y - hbx_fix_mul(local_rect->max_y, sy);
        out_world_rect->max_y = p.y - hbx_fix_mul(local_rect->min_y, sy);
    }

    hbx_rect_normalize(out_world_rect);
    return 1;
}

static int hbx_sync_box_world_rect(hbx_world *w, int box_index)
{
    hbx_box *bx;
    hbx_handle body_id;
    hbx_handle box_id;

    bx = &w->boxes[box_index];
    if (!bx->used)
    {
        return 0;
    }
    if (!(bx->flags & HBX_BOXF_ACTIVE))
    {
        return 0;
    }
    if (bx->body_index >= HBX_MAX_BODIES)
    {
        return 0;
    }
    if (!w->bodies[bx->body_index].used)
    {
        return 0;
    }
    if (!(w->bodies[bx->body_index].flags & HBX_BODYF_ACTIVE))
    {
        return 0;
    }

    body_id = hbx_body_handle_from_index(w, bx->body_index);
    box_id = hbx_box_handle_from_index(w, box_index);
    if (!hbx_build_world_rect(w, body_id, box_id, &bx->local_rect, &bx->world_rect))
    {
        return 0;
    }
    return 1;
}

static int hbx_overlap_aabb(
    const hbx_rect *a,
    const hbx_rect *b,
    hbx_v2 *out_normal,
    hbx_fix *out_depth,
    hbx_fix *out_dx,
    hbx_fix *out_dy)
{
    hbx_fix dx1;
    hbx_fix dx2;
    hbx_fix dy1;
    hbx_fix dy2;
    hbx_fix ox;
    hbx_fix oy;
    hbx_fix acx;
    hbx_fix bcx;
    hbx_fix acy;
    hbx_fix bcy;

    dx1 = a->max_x - b->min_x;
    dx2 = b->max_x - a->min_x;
    dy1 = a->max_y - b->min_y;
    dy2 = b->max_y - a->min_y;

    if (dx1 <= 0 || dx2 <= 0 || dy1 <= 0 || dy2 <= 0)
    {
        return 0;
    }

    ox = hbx_fix_min(dx1, dx2);
    oy = hbx_fix_min(dy1, dy2);

    acx = (a->min_x + a->max_x) / 2;
    bcx = (b->min_x + b->max_x) / 2;
    acy = (a->min_y + a->max_y) / 2;
    bcy = (b->min_y + b->max_y) / 2;

    if (ox <= oy)
    {
        out_normal->x = (acx <= bcx) ? HBX_FIX_ONE : (hbx_fix)(-HBX_FIX_ONE);
        out_normal->y = 0;
        *out_depth = ox;
        *out_dx = (acx <= bcx) ? (hbx_fix)(-ox) : ox;
        *out_dy = 0;
    }
    else
    {
        out_normal->x = 0;
        out_normal->y = (acy <= bcy) ? HBX_FIX_ONE : (hbx_fix)(-HBX_FIX_ONE);
        *out_depth = oy;
        *out_dx = 0;
        *out_dy = (acy <= bcy) ? (hbx_fix)(-oy) : oy;
    }

    return 1;
}

static hbx_pair_state *hbx_pair_find(hbx_world *w, hbx_handle a, hbx_handle b)
{
    int i;
    for (i = 0; i < HBX_MAX_PAIRS; ++i)
    {
        if (w->pairs[i].used && w->pairs[i].a == a && w->pairs[i].b == b)
        {
            return &w->pairs[i];
        }
    }
    return 0;
}

static hbx_pair_state *hbx_pair_find_or_add(hbx_world *w, hbx_handle a, hbx_handle b)
{
    int i;
    hbx_pair_state *p;
    p = hbx_pair_find(w, a, b);
    if (p)
    {
        return p;
    }
    for (i = 0; i < HBX_MAX_PAIRS; ++i)
    {
        if (!w->pairs[i].used)
        {
            memset(&w->pairs[i], 0, sizeof(w->pairs[i]));
            w->pairs[i].used = 1;
            w->pairs[i].a = a;
            w->pairs[i].b = b;
            return &w->pairs[i];
        }
    }
    w->overflow_flags |= HBX_OVERFLOW_PAIRS;
    return 0;
}

static int hbx_hit_memo_exists(
    const hbx_world *w,
    hbx_handle hit_box,
    hbx_handle hurt_box,
    hbx_u16 hit_epoch,
    hbx_u16 hurt_epoch)
{
    int i;
    for (i = 0; i < HBX_MAX_HIT_MEMO; ++i)
    {
        if (w->hit_memos[i].used &&
            w->hit_memos[i].hit_box == hit_box &&
            w->hit_memos[i].hurt_box == hurt_box &&
            w->hit_memos[i].hit_arm_epoch == hit_epoch &&
            w->hit_memos[i].hurt_arm_epoch == hurt_epoch)
        {
            return 1;
        }
    }
    return 0;
}

static void hbx_hit_memo_add(
    hbx_world *w,
    hbx_handle hit_box,
    hbx_handle hurt_box,
    hbx_u16 hit_epoch,
    hbx_u16 hurt_epoch)
{
    int i;
    for (i = 0; i < HBX_MAX_HIT_MEMO; ++i)
    {
        if (w->hit_memos[i].used &&
            w->hit_memos[i].hit_box == hit_box &&
            w->hit_memos[i].hurt_box == hurt_box)
        {
            w->hit_memos[i].hit_arm_epoch = hit_epoch;
            w->hit_memos[i].hurt_arm_epoch = hurt_epoch;
            return;
        }
    }
    for (i = 0; i < HBX_MAX_HIT_MEMO; ++i)
    {
        if (!w->hit_memos[i].used)
        {
            w->hit_memos[i].used = 1;
            w->hit_memos[i].hit_box = hit_box;
            w->hit_memos[i].hurt_box = hurt_box;
            w->hit_memos[i].hit_arm_epoch = hit_epoch;
            w->hit_memos[i].hurt_arm_epoch = hurt_epoch;
            return;
        }
    }
    w->overflow_flags |= HBX_OVERFLOW_MEMOS;
}

static void hbx_pair_begin_event(
    hbx_world *w,
    hbx_handle a,
    hbx_handle b,
    const hbx_box *abox,
    const hbx_box *bbox,
    const hbx_v2 *normal,
    hbx_fix depth,
    hbx_fix dx,
    hbx_fix dy)
{
    hbx_event e;
    memset(&e, 0, sizeof(e));
    e.type = HBX_EVT_PAIR_BEGIN;
    e.role_a = abox->role;
    e.role_b = bbox->role;
    e.semantic_bits = HBX_SEM_OVERLAP;
    e.step = w->step;
    e.a = a;
    e.b = b;
    e.body_a = hbx_body_handle_from_index(w, abox->body_index);
    e.body_b = hbx_body_handle_from_index(w, bbox->body_index);
    e.normal = *normal;
    e.depth = depth;
    e.dx = dx;
    e.dy = dy;
    hbx_event_push(w, &e);
}

static void hbx_pair_stay_event(
    hbx_world *w,
    hbx_handle a,
    hbx_handle b,
    const hbx_box *abox,
    const hbx_box *bbox,
    const hbx_v2 *normal,
    hbx_fix depth,
    hbx_fix dx,
    hbx_fix dy)
{
    hbx_event e;
    memset(&e, 0, sizeof(e));
    e.type = HBX_EVT_PAIR_STAY;
    e.role_a = abox->role;
    e.role_b = bbox->role;
    e.semantic_bits = HBX_SEM_OVERLAP;
    e.step = w->step;
    e.a = a;
    e.b = b;
    e.body_a = hbx_body_handle_from_index(w, abox->body_index);
    e.body_b = hbx_body_handle_from_index(w, bbox->body_index);
    e.normal = *normal;
    e.depth = depth;
    e.dx = dx;
    e.dy = dy;
    hbx_event_push(w, &e);
}

static void hbx_pair_end_event(hbx_world *w, hbx_pair_state *p)
{
    const hbx_box *abox;
    const hbx_box *bbox;
    hbx_event e;

    abox = hbx_box_const(w, p->a);
    bbox = hbx_box_const(w, p->b);
    if (!abox || !bbox)
    {
        return;
    }

    memset(&e, 0, sizeof(e));
    e.type = HBX_EVT_PAIR_END;
    e.role_a = abox->role;
    e.role_b = bbox->role;
    e.semantic_bits = HBX_SEM_OVERLAP;
    e.step = w->step;
    e.a = p->a;
    e.b = p->b;
    e.body_a = hbx_body_handle_from_index(w, abox->body_index);
    e.body_b = hbx_body_handle_from_index(w, bbox->body_index);
    hbx_event_push(w, &e);
}

static void hbx_hit_event(
    hbx_world *w,
    hbx_handle hit_id,
    hbx_handle hurt_id,
    const hbx_box *hit,
    const hbx_box *hurt,
    const hbx_v2 *normal,
    hbx_fix depth,
    hbx_fix dx,
    hbx_fix dy)
{
    hbx_event e;
    memset(&e, 0, sizeof(e));
    e.type = HBX_EVT_HIT;
    e.role_a = hit->role;
    e.role_b = hurt->role;
    e.semantic_bits = HBX_SEM_HIT_HURT;
    e.step = w->step;
    e.a = hit_id;
    e.b = hurt_id;
    e.body_a = hbx_body_handle_from_index(w, hit->body_index);
    e.body_b = hbx_body_handle_from_index(w, hurt->body_index);
    e.normal = *normal;
    e.depth = depth;
    e.dx = dx;
    e.dy = dy;
    hbx_event_push(w, &e);
}

static void hbx_push_event(
    hbx_world *w,
    hbx_handle a,
    hbx_handle b,
    const hbx_box *abox,
    const hbx_box *bbox,
    const hbx_v2 *normal,
    hbx_fix depth,
    hbx_fix dx,
    hbx_fix dy)
{
    hbx_event e;
    memset(&e, 0, sizeof(e));
    e.type = HBX_EVT_PUSH;
    e.role_a = abox->role;
    e.role_b = bbox->role;
    e.semantic_bits = HBX_SEM_PUSH_PUSH;
    e.step = w->step;
    e.a = a;
    e.b = b;
    e.body_a = hbx_body_handle_from_index(w, abox->body_index);
    e.body_b = hbx_body_handle_from_index(w, bbox->body_index);
    e.normal = *normal;
    e.depth = depth;
    e.dx = dx;
    e.dy = dy;
    hbx_event_push(w, &e);
}

static void hbx_accumulate_push(
    hbx_world *w,
    const hbx_box *abox,
    const hbx_box *bbox,
    hbx_fix dx,
    hbx_fix dy)
{
    hbx_body *ba;
    hbx_body *bb;
    int a_immovable;
    int b_immovable;

    if (abox->body_index == bbox->body_index)
    {
        return;
    }

    ba = &w->bodies[abox->body_index];
    bb = &w->bodies[bbox->body_index];
    a_immovable = (ba->flags & HBX_BODYF_IMMOVABLE) ? 1 : 0;
    b_immovable = (bb->flags & HBX_BODYF_IMMOVABLE) ? 1 : 0;

    if (a_immovable && b_immovable)
    {
        return;
    }

    if (a_immovable)
    {
        bb->pending_push.x -= dx;
        bb->pending_push.y -= dy;
    }
    else if (b_immovable)
    {
        ba->pending_push.x += dx;
        ba->pending_push.y += dy;
    }
    else
    {
        ba->pending_push.x += dx / 2;
        ba->pending_push.y += dy / 2;
        bb->pending_push.x -= dx / 2;
        bb->pending_push.y -= dy / 2;
    }
}

static void hbx_maybe_fire_hit(
    hbx_world *w,
    hbx_pair_state *pair,
    hbx_handle hit_id,
    hbx_handle hurt_id,
    const hbx_box *hit,
    const hbx_box *hurt,
    const hbx_v2 *normal,
    hbx_fix depth,
    hbx_fix dx,
    hbx_fix dy)
{
    int allow;

    if ((hit->trait_bits & hurt->accept_bits) == 0U)
    {
        return;
    }

    allow = 0;
    switch (hit->hit_mode)
    {
        case HBX_HITMODE_ON_TOUCH:
            if (!pair->touch_hit_done)
            {
                allow = 1;
                pair->touch_hit_done = 1;
            }
            break;

        case HBX_HITMODE_COOLDOWN:
            if (w->step >= pair->next_hit_step)
            {
                allow = 1;
                pair->next_hit_step = w->step + hit->cooldown_steps;
            }
            break;

        case HBX_HITMODE_EVERY_STEP:
            allow = 1;
            break;

        case HBX_HITMODE_ONCE_PER_ARM:
            if (!hbx_hit_memo_exists(
                    w,
                    hit_id,
                    hurt_id,
                    hit->arm_epoch,
                    hurt->arm_epoch))
            {
                allow = 1;
                hbx_hit_memo_add(
                    w,
                    hit_id,
                    hurt_id,
                    hit->arm_epoch,
                    hurt->arm_epoch);
            }
            break;

        default:
            if (!pair->touch_hit_done)
            {
                allow = 1;
                pair->touch_hit_done = 1;
            }
            break;
    }

    if (allow)
    {
        hbx_hit_event(w, hit_id, hurt_id, hit, hurt, normal, depth, dx, dy);
    }
}

void hbx_world_init(hbx_world *w, const hbx_world_desc *desc)
{
    memset(w, 0, sizeof(*w));
    if (desc)
    {
        w->desc = *desc;
    }
}

void hbx_world_reset(hbx_world *w)
{
    hbx_world_desc d;
    d = w->desc;
    memset(w, 0, sizeof(*w));
    w->desc = d;
}

hbx_handle hbx_body_create(hbx_world *w, const hbx_body_desc *desc)
{
    int i;
    hbx_body *b;
    for (i = 0; i < HBX_MAX_BODIES; ++i)
    {
        if (!w->bodies[i].used)
        {
            hbx_u16 gen;
            b = &w->bodies[i];
            gen = b->generation;
            if (gen == 0)
            {
                gen = 1;
            }
            memset(b, 0, sizeof(*b));
            b->used = 1;
            b->generation = gen;
            b->flags = HBX_BODYF_ACTIVE;
            b->pose.sx = HBX_FIX_ONE;
            b->pose.sy = HBX_FIX_ONE;
            b->pose.face_x = 1;
            b->pose.face_y = 1;
            if (desc)
            {
                b->user_tag = desc->user_tag;
                b->flags = desc->flags;
                b->pose = desc->pose;
                if (b->pose.sx == 0)
                {
                    b->pose.sx = HBX_FIX_ONE;
                }
                if (b->pose.sy == 0)
                {
                    b->pose.sy = HBX_FIX_ONE;
                }
                if (b->pose.face_x == 0)
                {
                    b->pose.face_x = 1;
                }
                if (b->pose.face_y == 0)
                {
                    b->pose.face_y = 1;
                }
            }
            return HBX_MAKE_HANDLE(i, b->generation);
        }
    }
    return HBX_INVALID_HANDLE;
}

int hbx_body_destroy(hbx_world *w, hbx_handle body)
{
    hbx_body *b;
    int i;
    b = hbx_body_mut(w, body);
    if (!b)
    {
        return 0;
    }
    for (i = 0; i < HBX_MAX_BOXES; ++i)
    {
        if (w->boxes[i].used && w->boxes[i].body_index == (hbx_u16)HBX_INDEX_FROM_HANDLE(body))
        {
            hbx_box_destroy(w, hbx_box_handle_from_index(w, i));
        }
    }
    {
        hbx_u16 gen;
        gen = (hbx_u16)(b->generation + 1);
        if (gen == 0)
        {
            gen = 1;
        }
        memset(b, 0, sizeof(*b));
        b->generation = gen;
    }
    return 1;
}

int hbx_body_set_pose(hbx_world *w, hbx_handle body, const hbx_pose *pose)
{
    hbx_body *b;
    b = hbx_body_mut(w, body);
    if (!b || !pose)
    {
        return 0;
    }
    b->pose = *pose;
    if (b->pose.sx == 0)
    {
        b->pose.sx = HBX_FIX_ONE;
    }
    if (b->pose.sy == 0)
    {
        b->pose.sy = HBX_FIX_ONE;
    }
    if (b->pose.face_x == 0)
    {
        b->pose.face_x = 1;
    }
    if (b->pose.face_y == 0)
    {
        b->pose.face_y = 1;
    }
    return 1;
}

int hbx_body_get(hbx_world *w, hbx_handle body, const hbx_body **out_body)
{
    const hbx_body *b;
    b = hbx_body_const(w, body);
    if (!b || !out_body)
    {
        return 0;
    }
    *out_body = b;
    return 1;
}

hbx_handle hbx_box_create(hbx_world *w, const hbx_box_desc *desc)
{
    int i;
    hbx_box *b;
    hbx_body *owner;
    if (!desc)
    {
        return HBX_INVALID_HANDLE;
    }
    owner = hbx_body_mut(w, desc->body);
    if (!owner)
    {
        return HBX_INVALID_HANDLE;
    }
    for (i = 0; i < HBX_MAX_BOXES; ++i)
    {
        if (!w->boxes[i].used)
        {
            hbx_u16 gen;
            b = &w->boxes[i];
            gen = b->generation;
            if (gen == 0)
            {
                gen = 1;
            }
            memset(b, 0, sizeof(*b));
            b->used = 1;
            b->generation = gen;
            b->body_index = (hbx_u16)HBX_INDEX_FROM_HANDLE(desc->body);
            b->role = desc->role;
            b->hit_mode = desc->hit_mode;
            b->cooldown_steps = desc->cooldown_steps;
            b->group = desc->group;
            b->priority = desc->priority;
            b->flags = desc->flags;
            b->layer_bits = desc->layer_bits;
            b->mask_bits = desc->mask_bits;
            b->trait_bits = desc->trait_bits;
            b->accept_bits = desc->accept_bits;
            b->user_tag = desc->user_tag;
            b->local_rect = desc->local_rect;
            b->arm_epoch = 1;
            return HBX_MAKE_HANDLE(i, b->generation);
        }
    }
    return HBX_INVALID_HANDLE;
}

int hbx_box_destroy(hbx_world *w, hbx_handle box)
{
    hbx_box *b;
    b = hbx_box_mut(w, box);
    if (!b)
    {
        return 0;
    }
    {
        hbx_u16 gen;
        gen = (hbx_u16)(b->generation + 1);
        if (gen == 0)
        {
            gen = 1;
        }
        memset(b, 0, sizeof(*b));
        b->generation = gen;
    }
    return 1;
}

int hbx_box_enable(hbx_world *w, hbx_handle box, int enabled)
{
    hbx_box *b;
    b = hbx_box_mut(w, box);
    if (!b)
    {
        return 0;
    }
    if (enabled)
    {
        if (!(b->flags & HBX_BOXF_ACTIVE))
        {
            ++b->arm_epoch;
            if (b->arm_epoch == 0)
            {
                ++b->arm_epoch;
            }
        }
        b->flags |= HBX_BOXF_ACTIVE;
    }
    else
    {
        b->flags &= ~HBX_BOXF_ACTIVE;
    }
    return 1;
}

int hbx_box_rearm(hbx_world *w, hbx_handle box)
{
    hbx_box *b;
    b = hbx_box_mut(w, box);
    if (!b)
    {
        return 0;
    }
    ++b->arm_epoch;
    if (b->arm_epoch == 0)
    {
        ++b->arm_epoch;
    }
    return 1;
}

int hbx_box_get(hbx_world *w, hbx_handle box, const hbx_box **out_box)
{
    const hbx_box *b;
    b = hbx_box_const(w, box);
    if (!b || !out_box)
    {
        return 0;
    }
    *out_box = b;
    return 1;
}

int hbx_box_get_world_rect(hbx_world *w, hbx_handle box, hbx_rect *out_rect)
{
    const hbx_box *b;
    b = hbx_box_const(w, box);
    if (!b || !out_rect)
    {
        return 0;
    }
    *out_rect = b->world_rect;
    return 1;
}

void hbx_world_begin(hbx_world *w)
{
    int i;
    w->begin_called = 1U;
    ++w->step;
    w->event_count = 0;
    w->overflow_flags = 0U;

    for (i = 0; i < HBX_MAX_BODIES; ++i)
    {
        w->bodies[i].pending_push.x = 0;
        w->bodies[i].pending_push.y = 0;
    }

    for (i = 0; i < HBX_MAX_BOXES; ++i)
    {
        if (w->boxes[i].used)
        {
            hbx_sync_box_world_rect(w, i);
        }
    }
}

void hbx_world_consider_pair(hbx_world *w, hbx_handle a, hbx_handle b)
{
    const hbx_box *abox;
    const hbx_box *bbox;
    hbx_handle lo;
    hbx_handle hi;
    hbx_pair_state *pair;
    hbx_v2 normal;
    hbx_fix depth;
    hbx_fix dx;
    hbx_fix dy;
    hbx_u32 semantic_bits;
    int same_body;
    int overlap;

    if (!w->begin_called || a == HBX_INVALID_HANDLE || b == HBX_INVALID_HANDLE || a == b)
    {
        return;
    }

    abox = hbx_box_const(w, a);
    bbox = hbx_box_const(w, b);
    if (!abox || !bbox)
    {
        return;
    }
    if (!(abox->flags & HBX_BOXF_ACTIVE) || !(bbox->flags & HBX_BOXF_ACTIVE))
    {
        return;
    }

    same_body = (abox->body_index == bbox->body_index) ? 1 : 0;
    if (same_body && !((abox->flags & HBX_BOXF_SELF_COLLIDE) && (bbox->flags & HBX_BOXF_SELF_COLLIDE)))
    {
        return;
    }

    if ((abox->layer_bits & bbox->mask_bits) == 0U ||
        (bbox->layer_bits & abox->mask_bits) == 0U)
    {
        return;
    }

    if (abox->group != 0 && abox->group == bbox->group)
    {
        return;
    }

    semantic_bits = HBX_SEM_OVERLAP;
    if ((abox->role == HBX_ROLE_HIT && bbox->role == HBX_ROLE_HURT) ||
        (abox->role == HBX_ROLE_HURT && bbox->role == HBX_ROLE_HIT))
    {
        semantic_bits |= HBX_SEM_HIT_HURT;
    }
    if (abox->role == HBX_ROLE_PUSH && bbox->role == HBX_ROLE_PUSH)
    {
        semantic_bits |= HBX_SEM_PUSH_PUSH;
    }

    if (w->desc.pair_filter_fn)
    {
        if (!w->desc.pair_filter_fn(w->desc.pair_filter_user, w, a, b, semantic_bits))
        {
            return;
        }
    }

    overlap = hbx_overlap_aabb(&abox->world_rect, &bbox->world_rect, &normal, &depth, &dx, &dy);
    if (!overlap)
    {
        return;
    }

    lo = (a < b) ? a : b;
    hi = (a < b) ? b : a;
    pair = hbx_pair_find_or_add(w, lo, hi);
    if (!pair)
    {
        return;
    }

    if (!pair->active)
    {
        pair->active = 1;
        pair->touch_hit_done = 0;
        pair->next_hit_step = 0;
        hbx_pair_begin_event(w, lo, hi, hbx_box_const(w, lo), hbx_box_const(w, hi), &normal, depth, dx, dy);
    }
    else if ((abox->flags & HBX_BOXF_EMIT_STAY) || (bbox->flags & HBX_BOXF_EMIT_STAY))
    {
        hbx_pair_stay_event(w, lo, hi, hbx_box_const(w, lo), hbx_box_const(w, hi), &normal, depth, dx, dy);
    }

    pair->last_seen_step = w->step;

    if (semantic_bits & HBX_SEM_HIT_HURT)
    {
        if (abox->role == HBX_ROLE_HIT)
        {
            hbx_maybe_fire_hit(w, pair, a, b, abox, bbox, &normal, depth, dx, dy);
        }
        else
        {
            hbx_v2 n2;
            n2.x = (hbx_fix)(-normal.x);
            n2.y = (hbx_fix)(-normal.y);
            hbx_maybe_fire_hit(w, pair, b, a, bbox, abox, &n2, depth, (hbx_fix)(-dx), (hbx_fix)(-dy));
        }
    }

    if (semantic_bits & HBX_SEM_PUSH_PUSH)
    {
        hbx_push_event(w, a, b, abox, bbox, &normal, depth, dx, dy);
        if (!(abox->flags & HBX_BOXF_SENSOR_ONLY) && !(bbox->flags & HBX_BOXF_SENSOR_ONLY))
        {
            hbx_accumulate_push(w, abox, bbox, dx, dy);
        }
    }
}

void hbx_world_end(hbx_world *w)
{
    int i;
    hbx_body *b;
    hbx_handle body_id;

    if (!w->begin_called)
    {
        return;
    }

    for (i = 0; i < HBX_MAX_PAIRS; ++i)
    {
        if (w->pairs[i].used)
        {
            if (w->pairs[i].active && w->pairs[i].last_seen_step != w->step)
            {
                hbx_pair_end_event(w, &w->pairs[i]);
                memset(&w->pairs[i], 0, sizeof(w->pairs[i]));
            }
        }
    }

    for (i = 0; i < HBX_MAX_BODIES; ++i)
    {
        b = &w->bodies[i];
        if (!b->used)
        {
            continue;
        }
        if (b->pending_push.x == 0 && b->pending_push.y == 0)
        {
            continue;
        }

        body_id = hbx_body_handle_from_index(w, i);
        if (w->desc.push_commit_fn != 0 && !(b->flags & HBX_BODYF_USE_INTERNAL))
        {
            w->desc.push_commit_fn(
                w->desc.push_commit_user,
                w,
                body_id,
                b->pending_push.x,
                b->pending_push.y);
        }
        else
        {
            b->pose.x += b->pending_push.x;
            b->pose.y += b->pending_push.y;
        }
    }

    w->begin_called = 0U;
}

void hbx_world_step_internal(hbx_world *w)
{
    int i;
    int j;
    hbx_world_begin(w);
    for (i = 0; i < HBX_MAX_BOXES; ++i)
    {
        if (!w->boxes[i].used || !(w->boxes[i].flags & HBX_BOXF_ACTIVE))
        {
            continue;
        }
        for (j = i + 1; j < HBX_MAX_BOXES; ++j)
        {
            if (!w->boxes[j].used || !(w->boxes[j].flags & HBX_BOXF_ACTIVE))
            {
                continue;
            }
            hbx_world_consider_pair(w, hbx_box_handle_from_index(w, i), hbx_box_handle_from_index(w, j));
        }
    }
    hbx_world_end(w);
}

int hbx_world_event_count(const hbx_world *w)
{
    return (int)w->event_count;
}

const hbx_event *hbx_world_event_at(const hbx_world *w, int index)
{
    if (index < 0 || index >= (int)w->event_count)
    {
        return 0;
    }
    return &w->events[index];
}
