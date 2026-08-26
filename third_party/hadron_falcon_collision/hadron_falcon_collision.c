/* hadron_falcon_collision.c
 *
 * Implementation of Hadron Falcon Collision System
 */

#include "hadron_falcon_collision.h"

/* ============================ */
/*       INTERNAL HELPERS       */
/* ============================ */

static hf_fp_t hf_abs_fp(hf_fp_t v);
static hfVec2 hf_vec2_neg(hfVec2 v);
static void hf_move_box_by(hfAABB *box, hfVec2 delta);
static void hf_push_box_along_normal(hfAABB *box, hfVec2 normal, hf_fp_t distance);
static int hf_index_is_ignored(int index, const int *ignored, int count);

static hf_fp_t hf_abs_fp(hf_fp_t v)
{
    if (v < 0) {
        return -v;
    }
    return v;
}

static hfVec2 hf_vec2_neg(hfVec2 v)
{
    hfVec2 r;
    r.x = -v.x;
    r.y = -v.y;
    return r;
}

static void hf_move_box_by(hfAABB *box, hfVec2 delta)
{
    box->min_x += delta.x;
    box->max_x += delta.x;
    box->min_y += delta.y;
    box->max_y += delta.y;
}

static void hf_push_box_along_normal(hfAABB *box, hfVec2 normal, hf_fp_t distance)
{
    hfVec2 delta;

    delta.x = HF_FP_MUL(normal.x, distance);
    delta.y = HF_FP_MUL(normal.y, distance);
    hf_move_box_by(box, delta);
}

static int hf_index_is_ignored(int index, const int *ignored, int count)
{
    int i;

    for (i = 0; i < count; ++i) {
        if (ignored[i] == index) {
            return 1;
        }
    }
    return 0;
}

/* ============================ */
/*           VECTORS            */
/* ============================ */

hfVec2 hf_vec2(hf_fp_t x, hf_fp_t y)
{
    hfVec2 v;
    v.x = x;
    v.y = y;
    return v;
}

hfVec2 hf_vec2_add(hfVec2 a, hfVec2 b)
{
    hfVec2 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    return r;
}

hfVec2 hf_vec2_sub(hfVec2 a, hfVec2 b)
{
    hfVec2 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    return r;
}

hfVec2 hf_vec2_scale(hfVec2 v, hf_fp_t s)
{
    hfVec2 r;
    r.x = HF_FP_MUL(v.x, s);
    r.y = HF_FP_MUL(v.y, s);
    return r;
}

/* ============================ */
/*             AABB             */
/* ============================ */

hfAABB hf_aabb_from_center(hfVec2 c, hfVec2 half)
{
    hfAABB b;
    b.min_x = c.x - half.x;
    b.max_x = c.x + half.x;
    b.min_y = c.y - half.y;
    b.max_y = c.y + half.y;
    return b;
}

hfVec2 hf_aabb_center(const hfAABB *b)
{
    hfVec2 c;
    c.x = (b->min_x + b->max_x) / 2;
    c.y = (b->min_y + b->max_y) / 2;
    return c;
}

/* ============================ */
/*       COLLISION FILTERING    */
/* ============================ */

int hf_can_collide(const hfCollider *a, const hfCollider *b)
{
    if ((a->mask_bits & b->category_bits) == 0) return 0;
    if ((b->mask_bits & a->category_bits) == 0) return 0;
    return 1;
}

/* ============================ */
/*         TEST 1D INTERVAL     */
/* ============================ */

int hf_interval_overlaps(hf_fp_t min_a, hf_fp_t max_a,
                         hf_fp_t min_b, hf_fp_t max_b)
{
#if HF_TOUCH_IS_COLLISION
    if (max_a < min_b) return 0;
    if (min_a > max_b) return 0;
#else
    if (max_a <= min_b) return 0;
    if (min_a >= max_b) return 0;
#endif
    return 1;
}

/* ============================ */
/*   TESTS AABB / CIRCLE / MIX  */
/* ============================ */

int hf_aabb_overlaps(const hfAABB *a, const hfAABB *b)
{
    if (!hf_interval_overlaps(a->min_x, a->max_x, b->min_x, b->max_x)) return 0;
    if (!hf_interval_overlaps(a->min_y, a->max_y, b->min_y, b->max_y)) return 0;
    return 1;
}

/* distance^2 between two points (without sqrt) */
hf_fp_t hf_vec2_len2(hfVec2 v)
{
    return HF_FP_MUL(v.x, v.x) + HF_FP_MUL(v.y, v.y);
}

/* Circle vs Circle */
int hf_circle_overlaps(const hfCircle *a, const hfCircle *b)
{
    hfVec2 d;
    hf_fp_t r;
    hf_fp_t r2;
    hf_fp_t dist2;

    d = hf_vec2_sub(b->center, a->center);
    r = a->radius + b->radius;
    r2 = HF_FP_MUL(r, r);
    dist2 = hf_vec2_len2(d);
#if HF_TOUCH_IS_COLLISION
    if (dist2 <= r2) return 1;
#else
    if (dist2 < r2) return 1;
#endif
    return 0;
}

/* AABB vs Circle: clamp circle center to AABB and check distance */
int hf_aabb_circle_overlaps(const hfAABB *box, const hfCircle *c)
{
    hf_fp_t cx = c->center.x;
    hf_fp_t cy = c->center.y;
    hf_fp_t closest_x = cx;
    hf_fp_t closest_y = cy;
    hfVec2 diff;
    hf_fp_t radius2;
    hf_fp_t dist2;

    if (closest_x < box->min_x) closest_x = box->min_x;
    else if (closest_x > box->max_x) closest_x = box->max_x;

    if (closest_y < box->min_y) closest_y = box->min_y;
    else if (closest_y > box->max_y) closest_y = box->max_y;

    diff.x = cx - closest_x;
    diff.y = cy - closest_y;

    radius2 = HF_FP_MUL(c->radius, c->radius);
    dist2 = hf_vec2_len2(diff);
#if HF_TOUCH_IS_COLLISION
    if (dist2 <= radius2)
        return 1;
#else
    if (dist2 < radius2)
        return 1;
#endif
    return 0;
}

/* ============================ */
/*      DETAILED 2D CONTACT     */
/* ============================ */

hfContact hf_contact_aabb_aabb(const hfAABB *a, const hfAABB *b)
{
    hfContact c;
    hf_fp_t overlap_x1;
    hf_fp_t overlap_x2;
    hf_fp_t overlap_y1;
    hf_fp_t overlap_y2;
    hf_fp_t dx1, dx2, dy1, dy2;
    hf_fp_t min_overlap;
    hfVec2 normal;

    c.has_contact = 0;
    c.normal = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));
    c.penetration = 0;

    if (!hf_aabb_overlaps(a, b)) {
        return c;
    }

    /* Overlap against each side */
    overlap_x1 = b->max_x - a->min_x; /* push A left  */
    overlap_x2 = a->max_x - b->min_x; /* push A right */
    overlap_y1 = b->max_y - a->min_y; /* push A up    */
    overlap_y2 = a->max_y - b->min_y; /* push A down  */

    dx1 = overlap_x1;
    dx2 = overlap_x2;
    dy1 = overlap_y1;
    dy2 = overlap_y2;

    /* Deterministic tie policy: X before Y. */
    min_overlap = dx1;
    normal = hf_vec2(HF_FP_FROM_INT(-1), HF_FP_FROM_INT(0));

    if (dx2 < min_overlap) {
        min_overlap = dx2;
        normal.x = HF_FP_FROM_INT(1);
        normal.y = HF_FP_FROM_INT(0);
    }
    if (dy1 < min_overlap) {
        min_overlap = dy1;
        normal.x = HF_FP_FROM_INT(0);
        normal.y = HF_FP_FROM_INT(-1);
    }
    if (dy2 < min_overlap) {
        min_overlap = dy2;
        normal.x = HF_FP_FROM_INT(0);
        normal.y = HF_FP_FROM_INT(1);
    }

    c.has_contact = 1;
    c.normal = normal;
    c.penetration = min_overlap;
    return c;
}

/* ============================ */
/*     SWEPT AABB (simple CCD)  */
/* ============================ */

int hf_sweep_aabb(
    const hfAABB *box,
    hfVec2 vel,
    const hfAABB *target,
    hf_fp_t *out_t,
    hfVec2 *out_normal
)
{
    hf_fp_t t_entry_x;
    hf_fp_t t_exit_x;
    hf_fp_t t_entry_y;
    hf_fp_t t_exit_y;
    hf_fp_t t_entry;
    hf_fp_t t_exit;
    hfVec2 normal_x;
    hfVec2 normal_y;
    hfVec2 normal;
    int overlap_x_start;
    int overlap_y_start;

    normal_x = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));
    normal_y = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));
    normal = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));

    overlap_x_start = hf_interval_overlaps(box->min_x, box->max_x,
                                         target->min_x, target->max_x);
    overlap_y_start = hf_interval_overlaps(box->min_y, box->max_y,
                                         target->min_y, target->max_y);

    if (hf_aabb_overlaps(box, target)) {
        hfContact contact;

        contact = hf_contact_aabb_aabb(box, target);
        *out_t = HF_TIME_FROM_INT(0);
        if (contact.has_contact) {
            *out_normal = hf_vec2_neg(contact.normal);
        } else {
            *out_normal = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));
        }
        return 1;
    }

    if (vel.x == 0 && vel.y == 0) {
        *out_t = HF_TIME_ONE;
        *out_normal = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));
        return 0;
    }

    /* X axis */
    if (vel.x == 0) {
        if (!hf_interval_overlaps(box->min_x, box->max_x,
                                  target->min_x, target->max_x)) {
            *out_t = HF_TIME_ONE;
            *out_normal = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));
            return 0;
        }
        t_entry_x = HF_TIME_FROM_INT(0);
        t_exit_x = HF_TIME_ONE;
    } else if (vel.x > 0) {
        t_entry_x = HF_TIME_DIV(target->min_x - box->max_x, vel.x);
        t_exit_x = HF_TIME_DIV(target->max_x - box->min_x, vel.x);
        normal_x = hf_vec2(HF_FP_FROM_INT(-1), HF_FP_FROM_INT(0));
    } else {
        t_entry_x = HF_TIME_DIV(target->max_x - box->min_x, vel.x);
        t_exit_x = HF_TIME_DIV(target->min_x - box->max_x, vel.x);
        normal_x = hf_vec2(HF_FP_FROM_INT(1), HF_FP_FROM_INT(0));
    }

    /* Y axis */
    if (vel.y == 0) {
        if (!hf_interval_overlaps(box->min_y, box->max_y,
                                  target->min_y, target->max_y)) {
            *out_t = HF_TIME_ONE;
            *out_normal = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));
            return 0;
        }
        t_entry_y = HF_TIME_FROM_INT(0);
        t_exit_y = HF_TIME_ONE;
    } else if (vel.y > 0) {
        t_entry_y = HF_TIME_DIV(target->min_y - box->max_y, vel.y);
        t_exit_y = HF_TIME_DIV(target->max_y - box->min_y, vel.y);
        normal_y = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(-1));
    } else {
        t_entry_y = HF_TIME_DIV(target->max_y - box->min_y, vel.y);
        t_exit_y = HF_TIME_DIV(target->min_y - box->max_y, vel.y);
        normal_y = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(1));
    }

    if (overlap_y_start && vel.x != 0 && t_entry_x < 0) {
        *out_t = HF_TIME_ONE;
        *out_normal = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));
        return 0;
    }

    if (overlap_x_start && vel.y != 0 && t_entry_y < 0) {
        *out_t = HF_TIME_ONE;
        *out_normal = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));
        return 0;
    }

    if (t_entry_x > t_entry_y) t_entry = t_entry_x; else t_entry = t_entry_y;
    if (t_exit_x < t_exit_y) t_exit = t_exit_x; else t_exit = t_exit_y;

    if (t_entry > t_exit) {
        *out_t = HF_TIME_ONE;
        *out_normal = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));
        return 0;
    }

    if (t_exit < 0) {
        *out_t = HF_TIME_ONE;
        *out_normal = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));
        return 0;
    }

    if (t_entry < 0 || t_entry > HF_TIME_ONE) {
        *out_t = HF_TIME_ONE;
        *out_normal = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));
        return 0;
    }

    if (t_entry_x > t_entry_y) {
        normal = normal_x;
    } else if (t_entry_y > t_entry_x) {
        normal = normal_y;
    } else {
        if (hf_abs_fp(vel.x) >= hf_abs_fp(vel.y)) {
            normal = normal_x;
        } else {
            normal = normal_y;
        }
    }

    *out_t = t_entry;
    *out_normal = normal;
    return 1;
}

/* ============================ */
/*      MOVE AABB VS WORLD      */
/* ============================ */

hfMoveHit hf_move_aabb(
    hfAABB *box,
    hfVec2 vel,
    const hfCollider *colliders,
    int count,
    int dynamic_id,
    hfCollisionCallback cb
)
{
    return hf_move_aabb_filtered(box, vel,
                                 HF_ALL_FILTER_BITS,
                                 HF_ALL_FILTER_BITS,
                                 colliders, count,
                                 dynamic_id, cb);
}

hfMoveHit hf_move_aabb_filtered(
    hfAABB *box,
    hfVec2 vel,
    unsigned short dynamic_category_bits,
    unsigned short dynamic_mask_bits,
    const hfCollider *colliders,
    int count,
    int dynamic_id,
    hfCollisionCallback cb
)
{
    hfMoveHit result;
    hf_fp_t remaining_t;
    int iter;
    hfCollider dynamic_proxy;
    int ignored_triggers[HF_MOVE_MAX_ITER];
    int ignored_trigger_count;

    result.hit = 0;
    result.collider_index = -1;
    result.normal = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));

    remaining_t = HF_TIME_ONE;

    dynamic_proxy.type = HF_SHAPE_AABB;
    dynamic_proxy.is_trigger = 0;
    dynamic_proxy.category_bits = dynamic_category_bits;
    dynamic_proxy.mask_bits = dynamic_mask_bits;
    dynamic_proxy.aabb = *box;
    dynamic_proxy.circle.center = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));
    dynamic_proxy.circle.radius = HF_FP_FROM_INT(0);
    dynamic_proxy.user_data = (void *)0;

    ignored_trigger_count = 0;
    for (iter = 0; iter < HF_MOVE_MAX_ITER; ++iter) {
        ignored_triggers[iter] = -1;
    }

    for (iter = 0; iter < HF_MOVE_MAX_ITER; ++iter) {
        hf_fp_t best_t;
        int best_index;
        hfVec2 best_normal;
        hfVec2 step_vel;
        int i;

        dynamic_proxy.aabb = *box;

        step_vel.x = HF_TIME_MUL(vel.x, remaining_t);
        step_vel.y = HF_TIME_MUL(vel.y, remaining_t);

        if (step_vel.x == 0 && step_vel.y == 0) {
            break;
        }

        best_t = HF_TIME_ONE;
        best_index = -1;
        best_normal = hf_vec2(HF_FP_FROM_INT(0), HF_FP_FROM_INT(0));

        /* Find the earliest impact. Prefer solids over triggers at equal time. */
        for (i = 0; i < count; ++i) {
            const hfCollider *c;
            hf_fp_t t;
            hfVec2 n;
            int hit;

            c = &colliders[i];

            if (c->type != HF_SHAPE_AABB) {
                /* HFCS v1 dynamic sweep only supports static AABBs. */
                continue;
            }

            if (c->is_trigger && hf_index_is_ignored(i, ignored_triggers, ignored_trigger_count)) {
                continue;
            }

            if (!hf_can_collide(&dynamic_proxy, c)) {
                continue;
            }

            hit = hf_sweep_aabb(box, step_vel, &c->aabb, &t, &n);
            if (!hit) {
                continue;
            }

            if (best_index == -1 || t < best_t) {
                best_t = t;
                best_index = i;
                best_normal = n;
            } else if (t == best_t) {
                const hfCollider *best_col;

                best_col = &colliders[best_index];
                if (best_col->is_trigger && !c->is_trigger) {
                    best_t = t;
                    best_index = i;
                    best_normal = n;
                }
            }
        }

        if (best_index == -1) {
            /* No collision: apply the rest of the movement and finish. */
            hf_move_box_by(box, step_vel);
            break;
        }

        /* Advance up to the impact time. */
        {
            hfVec2 move_delta;

            move_delta.x = HF_TIME_MUL(step_vel.x, best_t);
            move_delta.y = HF_TIME_MUL(step_vel.y, best_t);
            hf_move_box_by(box, move_delta);
        }

        {
            const hfCollider *hit_col;
            int blocked;

            hit_col = &colliders[best_index];
            blocked = hit_col->is_trigger ? 0 : 1;

            if (blocked) {
                if (best_t == 0 && hf_aabb_overlaps(box, &hit_col->aabb)) {
                    hfContact contact;

                    contact = hf_contact_aabb_aabb(box, &hit_col->aabb);
                    if (contact.has_contact) {
                        hfVec2 depenetration;

                        depenetration.x = -HF_FP_MUL(contact.normal.x, contact.penetration);
                        depenetration.y = -HF_FP_MUL(contact.normal.y, contact.penetration);
                        hf_move_box_by(box, depenetration);
                        best_normal = hf_vec2_neg(contact.normal);
                    }
                }

                if (HF_SEPARATION_BIAS > 0) {
                    hf_push_box_along_normal(box, best_normal, HF_SEPARATION_BIAS);
                }

                if (best_normal.x < 0 && vel.x > 0) vel.x = 0;
                if (best_normal.x > 0 && vel.x < 0) vel.x = 0;
                if (best_normal.y < 0 && vel.y > 0) vel.y = 0;
                if (best_normal.y > 0 && vel.y < 0) vel.y = 0;

                result.hit = 1;
                result.collider_index = best_index;
                result.normal = best_normal;
            } else {
                if (ignored_trigger_count < HF_MOVE_MAX_ITER) {
                    ignored_triggers[ignored_trigger_count] = best_index;
                    ++ignored_trigger_count;
                }
            }

            if (cb) {
                cb(dynamic_id, box, best_index, hit_col, best_normal, blocked);
            }
        }

        /* Consume the portion of the step that was used. */
        remaining_t = HF_TIME_MUL(remaining_t, (HF_TIME_ONE - best_t));
        if (remaining_t <= 0) {
            break;
        }
    }

    return result;
}
