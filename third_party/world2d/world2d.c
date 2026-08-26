#include "world2d.h"

static void w2_log(w2_world* w, const char* msg)
{
    if (w != 0 && w->log_fn != 0) {
        w->log_fn(w->log_user, msg);
    }
}

static w2_i32 w2_abs_i32(w2_i32 v)
{
    return (v < 0) ? -v : v;
}

static w2_i32 w2_min_i32(w2_i32 a, w2_i32 b)
{
    return (a < b) ? a : b;
}

static w2_i32 w2_max_i32(w2_i32 a, w2_i32 b)
{
    return (a > b) ? a : b;
}

static int w2_grid_rebuild_if_needed(w2_world* w);
static int w2_entity_depenetrate_internal(w2_world* w, w2_entity* e,
                                          w2_u32 ignore_id, w2_i16 max_iterations);

static w2_i16 w2_find_slot(w2_world* w)
{
    w2_i16 i;
    for (i = 0; i < w->max_ents; ++i) {
        if ((w->ents[i].flags & (w2_u16)W2_E_ALIVE) == 0u) {
            return i;
        }
    }
    return (w2_i16)-1;
}

static w2_i16 w2_find_index_by_id(w2_world* w, w2_u32 id)
{
    w2_i16 i;

    if (w == 0 || id == 0u) {
        return (w2_i16)-1;
    }

    for (i = 0; i < w->max_ents; ++i) {
        if ((w->ents[i].flags & (w2_u16)W2_E_ALIVE) != 0u && w->ents[i].id == id) {
            return i;
        }
    }

    return (w2_i16)-1;
}

static w2_i32 w2_clamp_i32(w2_i32 v, w2_i32 lo, w2_i32 hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

static w2_i32 w2_div_floor(w2_i32 a, w2_i32 b)
{
    w2_i32 q;
    w2_i32 r;

    q = a / b;
    r = a % b;
    if (r != 0 && a < 0) {
        --q;
    }
    return q;
}

static w2_i32 w2_cell_x(const w2_grid* g, w2_i32 x)
{
    return w2_div_floor(x - g->origin_x, g->cell_size);
}

static w2_i32 w2_cell_y(const w2_grid* g, w2_i32 y)
{
    return w2_div_floor(y - g->origin_y, g->cell_size);
}

static w2_i32 w2_grid_cell_index(const w2_grid* g, w2_i32 cx, w2_i32 cy)
{
    if (cx < 0 || cy < 0 || cx >= g->cols || cy >= g->rows) {
        return (w2_i32)-1;
    }
    return cy * g->cols + cx;
}

static void w2_grid_clear(w2_world* w)
{
    w2_i32 i;
    w2_i32 n;

    if (w == 0 || w->use_grid == 0u) {
        return;
    }

    n = w->grid.cols * w->grid.rows;
    for (i = 0; i < n; ++i) {
        w->grid.cell_head[i] = (w2_i16)-1;
    }
    for (i = 0; i < w->max_ents; ++i) {
        w->grid.ent_next[i] = (w2_i16)-1;
    }
}

static int w2_grid_insert(w2_world* w, w2_i16 ent_index)
{
    w2_entity* e;
    w2_grid* g;
    w2_i32 cx;
    w2_i32 cy;
    w2_i32 cell;

    if (w == 0 || w->use_grid == 0u) {
        return 0;
    }

    g = &w->grid;
    e = &w->ents[ent_index];

    cx = w2_cell_x(g, e->pos.x);
    cy = w2_cell_y(g, e->pos.y);

    if (cx < 0 || cy < 0 || cx >= g->cols || cy >= g->rows) {
        return 0;
    }

    cell = w2_grid_cell_index(g, cx, cy);
    if (cell < 0) {
        return 0;
    }

    g->ent_next[ent_index] = g->cell_head[cell];
    g->cell_head[cell] = ent_index;
    return 1;
}

static int w2_should_test(const w2_entity* a, const w2_entity* b)
{
    if ((a->flags & (w2_u16)W2_E_ALIVE) == 0u) {
        return 0;
    }
    if ((b->flags & (w2_u16)W2_E_ALIVE) == 0u) {
        return 0;
    }
    if (a->id == b->id) {
        return 0;
    }
    if ((a->flags & (w2_u16)W2_E_NOCLIP) != 0u) {
        return 0;
    }
    if ((b->flags & (w2_u16)W2_E_NOCLIP) != 0u) {
        return 0;
    }
    if ((a->mask & b->layer) == 0u) {
        return 0;
    }
    if ((b->mask & a->layer) == 0u) {
        return 0;
    }
    if ((a->flags & (w2_u16)W2_E_STATIC) != 0u &&
        (b->flags & (w2_u16)W2_E_STATIC) != 0u) {
        return 0;
    }
    return 1;
}

w2_aabb w2_entity_aabb(const w2_entity* e)
{
    w2_aabb b;

    b.minx = e->pos.x - e->half.x;
    b.miny = e->pos.y - e->half.y;
    b.maxx = e->pos.x + e->half.x;
    b.maxy = e->pos.y + e->half.y;

    return b;
}

int w2_aabb_overlap(const w2_aabb* a, const w2_aabb* b)
{
    if (a->maxx < b->minx) {
        return 0;
    }
    if (a->minx > b->maxx) {
        return 0;
    }
    if (a->maxy < b->miny) {
        return 0;
    }
    if (a->miny > b->maxy) {
        return 0;
    }
    return 1;
}

static int w2_entity_is_oneway(const w2_entity* e)
{
    return ((e->flags & (w2_u16)W2_E_ONEWAY) != 0u) ? 1 : 0;
}

static int w2_entity_is_platform(const w2_entity* e)
{
    return ((e->flags & (w2_u16)W2_E_PLATFORM) != 0u) ? 1 : 0;
}

static int w2_oneway_blocks_platform_entity(const w2_entity* platform, const w2_entity* other)
{
    w2_i32 platform_top;
    w2_i32 other_bottom;

    platform_top = platform->pos.y - platform->half.y;
    other_bottom = other->pos.y + other->half.y;

    if (other_bottom > (platform_top + (w2_i32)W2_ONEWAY_SLOP)) {
        return 0;
    }
    if (other->vel.y < 0) {
        return 0;
    }
    return 1;
}

static int w2_oneway_blocks_solver(const w2_entity* a, const w2_entity* b)
{
    if (w2_entity_is_oneway(a)) {
        if (w2_oneway_blocks_platform_entity(a, b)) {
            return 1;
        }
    }
    if (w2_entity_is_oneway(b)) {
        if (w2_oneway_blocks_platform_entity(b, a)) {
            return 1;
        }
    }
    return 0;
}

static int w2_overlap_interval(w2_i32 amin, w2_i32 amax, w2_i32 bmin, w2_i32 bmax)
{
    if (amax < bmin) {
        return 0;
    }
    if (amin > bmax) {
        return 0;
    }
    return 1;
}

static int w2_frac_cmp_positive(w2_i32 a_num, w2_i32 a_den, w2_i32 b_num, w2_i32 b_den)
{
    int reverse;

    reverse = 0;
    for (;;) {
        w2_i32 qa;
        w2_i32 qb;
        w2_i32 ra;
        w2_i32 rb;

        qa = a_num / a_den;
        qb = b_num / b_den;
        ra = a_num % a_den;
        rb = b_num % b_den;

        if (qa < qb) {
            return reverse ? 1 : -1;
        }
        if (qa > qb) {
            return reverse ? -1 : 1;
        }

        if (ra == 0 || rb == 0) {
            if (ra == 0 && rb == 0) {
                return 0;
            }
            if (ra == 0) {
                return reverse ? 1 : -1;
            }
            return reverse ? -1 : 1;
        }

        a_num = a_den;
        a_den = ra;
        b_num = b_den;
        b_den = rb;
        reverse = !reverse;
    }
}

static int w2_frac_cmp(w2_i32 a_num, w2_i32 a_den, w2_i32 b_num, w2_i32 b_den)
{
    int a_neg;
    int b_neg;

    if (a_den < 0) {
        a_den = -a_den;
        a_num = -a_num;
    }
    if (b_den < 0) {
        b_den = -b_den;
        b_num = -b_num;
    }

    a_neg = (a_num < 0) ? 1 : 0;
    b_neg = (b_num < 0) ? 1 : 0;

    if (a_neg != b_neg) {
        return a_neg ? -1 : 1;
    }

    if (a_neg) {
        return -w2_frac_cmp_positive(-a_num, a_den, -b_num, b_den);
    }
    return w2_frac_cmp_positive(a_num, a_den, b_num, b_den);
}

static int w2_frac_gt(w2_i32 a_num, w2_i32 a_den, w2_i32 b_num, w2_i32 b_den)
{
    return (w2_frac_cmp(a_num, a_den, b_num, b_den) > 0) ? 1 : 0;
}

static int w2_frac_lt(w2_i32 a_num, w2_i32 a_den, w2_i32 b_num, w2_i32 b_den)
{
    return (w2_frac_cmp(a_num, a_den, b_num, b_den) < 0) ? 1 : 0;
}

static int w2_entity_is_riding(const w2_entity* rider, const w2_entity* platform)
{
    w2_i32 rider_bottom;
    w2_i32 platform_top;
    w2_i32 tol;

    rider_bottom = rider->pos.y + rider->half.y;
    platform_top = platform->pos.y - platform->half.y;
    tol = (w2_i32)W2_PLATFORM_RIDE_SLOP;

    if (!w2_overlap_interval(rider->pos.x - rider->half.x, rider->pos.x + rider->half.x,
                             platform->pos.x - platform->half.x, platform->pos.x + platform->half.x)) {
        return 0;
    }

    if (rider->pos.y > platform->pos.y) {
        return 0;
    }

    if (rider_bottom >= (platform_top - tol) && rider_bottom <= (platform_top + tol)) {
        return 1;
    }
    return 0;
}

static int w2_aabb_penetrating(const w2_aabb* a, const w2_aabb* b)
{
    if (a->maxx <= b->minx) {
        return 0;
    }
    if (a->minx >= b->maxx) {
        return 0;
    }
    if (a->maxy <= b->miny) {
        return 0;
    }
    if (a->miny >= b->maxy) {
        return 0;
    }
    return 1;
}

static void w2_mark_grid_dirty(w2_world* w)
{
    if (w != 0) {
        w->grid_dirty = 1u;
    }
}

static w2_u16 w2_next_scratch_stamp(w2_world* w)
{
    w2_i16 i;

    if (w == 0) {
        return 1u;
    }

    ++w->scratch_counter;
    if (w->scratch_counter == 0u) {
        w->scratch_counter = 1u;
        for (i = 0; i < w->max_ents; ++i) {
            w->ents[i].scratch_stamp = 0u;
        }
    }
    return w->scratch_counter;
}

static w2_i32 w2_grid_neighbor_radius_axis(w2_i32 max_half, w2_i32 cell_size)
{
    w2_i32 reach;

    if (cell_size <= 0) {
        return 0;
    }

    reach = max_half + max_half;
    return (reach / cell_size) + 1;
}

static void w2_expand_box_for_center_grid(w2_world* w, w2_aabb* box)
{
    if (w == 0 || box == 0) {
        return;
    }

    box->minx -= w->grid_max_half_x;
    box->maxx += w->grid_max_half_x;
    box->miny -= w->grid_max_half_y;
    box->maxy += w->grid_max_half_y;
}

static void w2_box_to_cell_range(w2_world* w, const w2_aabb* box,
                                 w2_i32* out_min_cx, w2_i32* out_max_cx,
                                 w2_i32* out_min_cy, w2_i32* out_max_cy)
{
    if (w == 0 || box == 0 || out_min_cx == 0 || out_max_cx == 0 ||
        out_min_cy == 0 || out_max_cy == 0) {
        return;
    }

    *out_min_cx = w2_clamp_i32(w2_cell_x(&w->grid, box->minx), 0, w->grid.cols - 1);
    *out_max_cx = w2_clamp_i32(w2_cell_x(&w->grid, box->maxx), 0, w->grid.cols - 1);
    *out_min_cy = w2_clamp_i32(w2_cell_y(&w->grid, box->miny), 0, w->grid.rows - 1);
    *out_max_cy = w2_clamp_i32(w2_cell_y(&w->grid, box->maxy), 0, w->grid.rows - 1);
}

static void w2_grid_rebuild(w2_world* w)
{
    w2_i16 i;
    w2_i32 max_half_x;
    w2_i32 max_half_y;

    if (w == 0 || w->use_grid == 0u) {
        return;
    }

    w2_grid_clear(w);
    max_half_x = 0;
    max_half_y = 0;
    w->grid_has_outside = 0u;

    for (i = 0; i < w->max_ents; ++i) {
        if ((w->ents[i].flags & (w2_u16)W2_E_ALIVE) == 0u) {
            continue;
        }
        if (w->ents[i].half.x > max_half_x) {
            max_half_x = w->ents[i].half.x;
        }
        if (w->ents[i].half.y > max_half_y) {
            max_half_y = w->ents[i].half.y;
        }
        if (!w2_grid_insert(w, i)) {
            w->grid_has_outside = 1u;
        }
    }

    w->grid_max_half_x = max_half_x;
    w->grid_max_half_y = max_half_y;
    w->grid_dirty = 0u;
}

static int w2_grid_rebuild_if_needed(w2_world* w)
{
    if (w == 0 || w->use_grid == 0u) {
        return 0;
    }
    if (w->grid_dirty != 0u) {
        w2_grid_rebuild(w);
    }
    return (w->grid_has_outside == 0u) ? 1 : 0;
}

static int w2_raycast_aabb_single(w2_i32 ox, w2_i32 oy, w2_i32 dx, w2_i32 dy, const w2_aabb* b,
                                  w2_i32* out_t_num, w2_i32* out_t_den, w2_i32* out_nx, w2_i32* out_ny)
{
    w2_i32 tx_entry_num;
    w2_i32 tx_exit_num;
    w2_i32 ty_entry_num;
    w2_i32 ty_exit_num;
    w2_i32 tx_den;
    w2_i32 ty_den;
    w2_i32 entry_num;
    w2_i32 entry_den;
    w2_i32 exit_num;
    w2_i32 exit_den;
    w2_i32 nx;
    w2_i32 ny;
    w2_i32 x_nx;
    w2_i32 y_ny;

    if (dx == 0 && (ox < b->minx || ox > b->maxx)) {
        return 0;
    }
    if (dy == 0 && (oy < b->miny || oy > b->maxy)) {
        return 0;
    }

    if (dx > 0) {
        tx_entry_num = b->minx - ox;
        tx_exit_num = b->maxx - ox;
        tx_den = dx;
        x_nx = -1;
    } else if (dx < 0) {
        tx_entry_num = ox - b->maxx;
        tx_exit_num = ox - b->minx;
        tx_den = -dx;
        x_nx = 1;
    } else {
        tx_entry_num = -W2_I32_MAX;
        tx_exit_num = W2_I32_MAX;
        tx_den = 1;
        x_nx = 0;
    }

    if (dy > 0) {
        ty_entry_num = b->miny - oy;
        ty_exit_num = b->maxy - oy;
        ty_den = dy;
        y_ny = -1;
    } else if (dy < 0) {
        ty_entry_num = oy - b->maxy;
        ty_exit_num = oy - b->miny;
        ty_den = -dy;
        y_ny = 1;
    } else {
        ty_entry_num = -W2_I32_MAX;
        ty_exit_num = W2_I32_MAX;
        ty_den = 1;
        y_ny = 0;
    }

    entry_num = tx_entry_num;
    entry_den = tx_den;
    nx = x_nx;
    ny = 0;

    if (w2_frac_gt(ty_entry_num, ty_den, entry_num, entry_den)) {
        entry_num = ty_entry_num;
        entry_den = ty_den;
        nx = 0;
        ny = y_ny;
    }

    exit_num = tx_exit_num;
    exit_den = tx_den;
    if (w2_frac_lt(ty_exit_num, ty_den, exit_num, exit_den)) {
        exit_num = ty_exit_num;
        exit_den = ty_den;
    }

    if (w2_frac_gt(entry_num, entry_den, exit_num, exit_den)) {
        return 0;
    }
    if (entry_num < 0) {
        entry_num = 0;
        entry_den = 1;
        nx = 0;
        ny = 0;
    }
    if (entry_num > entry_den) {
        return 0;
    }

    *out_t_num = entry_num;
    *out_t_den = entry_den;
    *out_nx = nx;
    *out_ny = ny;
    return 1;
}

static void w2_apply_resolution(w2_entity* e, w2_i32 dx, w2_i32 dy)
{
    e->pos.x += dx;
    e->pos.y += dy;

    if (dx != 0) {
        e->vel.x = 0;
    }
    if (dy != 0) {
        e->vel.y = 0;
    }
}

static void w2_mark_touch(w2_entity* e, w2_i32 dx, w2_i32 dy)
{
    if (dx > 0) {
        e->touch_mask = (w2_u8)(e->touch_mask | (w2_u8)W2_T_LEFT);
    } else if (dx < 0) {
        e->touch_mask = (w2_u8)(e->touch_mask | (w2_u8)W2_T_RIGHT);
    }

    if (dy > 0) {
        e->touch_mask = (w2_u8)(e->touch_mask | (w2_u8)W2_T_UP);
    } else if (dy < 0) {
        e->touch_mask = (w2_u8)(e->touch_mask | (w2_u8)W2_T_DOWN);
    }
}

static void w2_resolve_pair(w2_entity* a, w2_entity* b, w2_i32* out_dx, w2_i32* out_dy)
{
    w2_u16 a_static;
    w2_u16 b_static;
    w2_aabb A;
    w2_aabb B;
    w2_i32 move_l;
    w2_i32 move_r;
    w2_i32 move_d;
    w2_i32 move_u;
    w2_i32 ax;
    w2_i32 bx;
    w2_i32 ay;
    w2_i32 by;
    w2_i32 best;
    w2_i32 dx;
    w2_i32 dy;
    w2_i32 a_dx;
    w2_i32 a_dy;
    w2_i32 b_dx;
    w2_i32 b_dy;

    *out_dx = 0;
    *out_dy = 0;

    a_static = (w2_u16)(a->flags & (w2_u16)W2_E_STATIC);
    b_static = (w2_u16)(b->flags & (w2_u16)W2_E_STATIC);

    A = w2_entity_aabb(a);
    B = w2_entity_aabb(b);

    move_l = B.minx - A.maxx;
    move_r = B.maxx - A.minx;
    move_d = B.miny - A.maxy;
    move_u = B.maxy - A.miny;

    ax = w2_abs_i32(move_l);
    bx = w2_abs_i32(move_r);
    ay = w2_abs_i32(move_d);
    by = w2_abs_i32(move_u);

    best = ax;
    dx = move_l;
    dy = 0;

    if (bx < best) {
        best = bx;
        dx = move_r;
        dy = 0;
    }
    if (ay < best) {
        best = ay;
        dx = 0;
        dy = move_d;
    }
    if (by < best) {
        dx = 0;
        dy = move_u;
    }

    *out_dx = dx;
    *out_dy = dy;

    if (a_static != 0u && b_static == 0u) {
        w2_apply_resolution(b, -dx, -dy);
        w2_mark_touch(b, -dx, -dy);
        w2_mark_touch(a, dx, dy);
        return;
    }
    if (a_static == 0u && b_static != 0u) {
        w2_apply_resolution(a, dx, dy);
        w2_mark_touch(a, dx, dy);
        w2_mark_touch(b, -dx, -dy);
        return;
    }

    a_dx = dx / 2;
    a_dy = dy / 2;
    b_dx = -(dx - a_dx);
    b_dy = -(dy - a_dy);

    w2_apply_resolution(a, a_dx, a_dy);
    w2_apply_resolution(b, b_dx, b_dy);
    w2_mark_touch(a, a_dx, a_dy);
    w2_mark_touch(b, b_dx, b_dy);
}

static void w2_pair_process(w2_world* w, w2_i16 ia, w2_i16 ib)
{
    w2_entity* A;
    w2_entity* B;
    w2_aabb aabbA;
    w2_aabb aabbB;
    w2_i32 sep_x;
    w2_i32 sep_y;

    A = &w->ents[ia];
    B = &w->ents[ib];

    if (!w2_should_test(A, B)) {
        return;
    }

    aabbA = w2_entity_aabb(A);
    aabbB = w2_entity_aabb(B);

    if (!w2_aabb_overlap(&aabbA, &aabbB)) {
        return;
    }

    A->overlap_this_frame = 1u;
    B->overlap_this_frame = 1u;

    if (w->on_overlap != 0) {
        w->on_overlap(w, A->id, B->id, w->on_overlap_user);
    }

    if ((A->flags & (w2_u16)W2_E_TRIGGER) != 0u ||
        (B->flags & (w2_u16)W2_E_TRIGGER) != 0u) {
        return;
    }

    if (((A->flags & (w2_u16)W2_E_SOLID) == 0u) ||
        ((B->flags & (w2_u16)W2_E_SOLID) == 0u)) {
        return;
    }

    if ((w2_entity_is_oneway(A) || w2_entity_is_oneway(B)) && !w2_oneway_blocks_solver(A, B)) {
        return;
    }

    w2_resolve_pair(A, B, &sep_x, &sep_y);

    if (sep_x != 0 || sep_y != 0) {
        w2_mark_grid_dirty(w);
    }

    if (w->on_contact != 0 && (sep_x != 0 || sep_y != 0)) {
        w->on_contact(w, A->id, B->id, sep_x, sep_y, w->on_contact_user);
    }
}

static void w2_world_collide_naive(w2_world* w)
{
    w2_i16 i;
    w2_i16 j;

    for (i = 0; i < w->max_ents; ++i) {
        if ((w->ents[i].flags & (w2_u16)W2_E_ALIVE) == 0u) {
            continue;
        }
        for (j = (w2_i16)(i + 1); j < w->max_ents; ++j) {
            if ((w->ents[j].flags & (w2_u16)W2_E_ALIVE) == 0u) {
                continue;
            }
            w2_pair_process(w, i, j);
        }
    }
}

static void w2_compare_cell_lists(w2_world* w, w2_i16 a_head, w2_i16 b_head, int same_list)
{
    w2_i16 a;
    w2_i16 b;

    if (same_list) {
        for (a = a_head; a != (w2_i16)-1; a = w->grid.ent_next[a]) {
            for (b = w->grid.ent_next[a]; b != (w2_i16)-1; b = w->grid.ent_next[b]) {
                w2_pair_process(w, a, b);
            }
        }
    } else {
        for (a = a_head; a != (w2_i16)-1; a = w->grid.ent_next[a]) {
            for (b = b_head; b != (w2_i16)-1; b = w->grid.ent_next[b]) {
                w2_pair_process(w, a, b);
            }
        }
    }
}

static void w2_world_collide_grid(w2_world* w)
{
    w2_i32 cx;
    w2_i32 cy;
    w2_i32 cell;
    w2_i16 head;
    w2_i32 radius_x;
    w2_i32 radius_y;

    radius_x = w2_grid_neighbor_radius_axis(w->grid_max_half_x, w->grid.cell_size);
    radius_y = w2_grid_neighbor_radius_axis(w->grid_max_half_y, w->grid.cell_size);

    for (cy = 0; cy < w->grid.rows; ++cy) {
        for (cx = 0; cx < w->grid.cols; ++cx) {
            w2_i32 off_y;
            w2_i32 off_x;

            cell = cy * w->grid.cols + cx;
            head = w->grid.cell_head[cell];
            if (head == (w2_i16)-1) {
                continue;
            }

            w2_compare_cell_lists(w, head, head, 1);

            for (off_y = 0; off_y <= radius_y; ++off_y) {
                for (off_x = -radius_x; off_x <= radius_x; ++off_x) {
                    w2_i32 neighbor;

                    if (off_y == 0 && off_x <= 0) {
                        continue;
                    }

                    neighbor = w2_grid_cell_index(&w->grid, cx + off_x, cy + off_y);
                    if (neighbor >= 0 && w->grid.cell_head[neighbor] != (w2_i16)-1) {
                        w2_compare_cell_lists(w, head, w->grid.cell_head[neighbor], 0);
                    }
                }
            }
        }
    }
}

void w2_world_init(w2_world* w,
                   w2_entity* entity_buffer,
                   w2_i16 max_entities,
                   w2_log_fn log_fn,
                   void* log_user)
{
    w2_i16 i;

    if (w == 0 || entity_buffer == 0 || max_entities <= 0) {
        return;
    }

    w->ents = entity_buffer;
    w->max_ents = max_entities;
    w->alive_count = 0;
    w->next_id = 1u;

    w->use_grid = 0u;
    w->solver_iterations = 1u;
    w->grid_dirty = 1u;
    w->grid_has_outside = 0u;
    w->scratch_counter = 0u;
    w->grid_max_half_x = 0;
    w->grid_max_half_y = 0;
    w->grid.cell_size = 0;
    w->grid.origin_x = 0;
    w->grid.origin_y = 0;
    w->grid.cols = 0;
    w->grid.rows = 0;
    w->grid.cell_head = 0;
    w->grid.ent_next = 0;

    w->on_overlap = 0;
    w->on_overlap_user = 0;
    w->on_contact = 0;
    w->on_contact_user = 0;

    w->log_fn = log_fn;
    w->log_user = log_user;

    for (i = 0; i < max_entities; ++i) {
        w->ents[i].id = 0u;
        w->ents[i].flags = 0u;
        w->ents[i].layer = 0u;
        w->ents[i].mask = 0u;
        w->ents[i].pos.x = 0;
        w->ents[i].pos.y = 0;
        w->ents[i].vel.x = 0;
        w->ents[i].vel.y = 0;
        w->ents[i].half.x = 0;
        w->ents[i].half.y = 0;
        w->ents[i].overlap_this_frame = 0u;
        w->ents[i].touch_mask = 0u;
        w->ents[i].scratch_stamp = 0u;
        w->ents[i].user_data = 0;
    }
}

void w2_world_enable_grid(w2_world* w,
                          w2_i32 cell_size,
                          w2_i32 origin_x,
                          w2_i32 origin_y,
                          w2_i32 cols,
                          w2_i32 rows,
                          w2_i16* cell_head_buffer,
                          w2_i16* ent_next_buffer)
{
    if (w == 0) {
        return;
    }
    if (cell_size <= 0 || cols <= 0 || rows <= 0) {
        w2_log(w, "w2_world_enable_grid: invalid grid size");
        return;
    }
    if (cell_head_buffer == 0 || ent_next_buffer == 0) {
        w2_log(w, "w2_world_enable_grid: null buffers");
        return;
    }

    w->use_grid = 1u;
    w->grid.cell_size = cell_size;
    w->grid.origin_x = origin_x;
    w->grid.origin_y = origin_y;
    w->grid.cols = cols;
    w->grid.rows = rows;
    w->grid.cell_head = cell_head_buffer;
    w->grid.ent_next = ent_next_buffer;
    w->grid_max_half_x = 0;
    w->grid_max_half_y = 0;
    w->grid_dirty = 1u;
    w->grid_has_outside = 0u;

    w2_grid_clear(w);
}

void w2_world_disable_grid(w2_world* w)
{
    if (w == 0) {
        return;
    }
    w->use_grid = 0u;
    w->grid_dirty = 1u;
    w->grid_has_outside = 0u;
    w->grid_max_half_x = 0;
    w->grid_max_half_y = 0;
}

void w2_world_set_overlap_callback(w2_world* w,
                                   w2_overlap_fn fn,
                                   void* user)
{
    if (w == 0) {
        return;
    }
    w->on_overlap = fn;
    w->on_overlap_user = user;
}

void w2_world_set_contact_callback(w2_world* w,
                                   w2_contact_fn fn,
                                   void* user)
{
    if (w == 0) {
        return;
    }
    w->on_contact = fn;
    w->on_contact_user = user;
}

void w2_world_set_solver_iterations(w2_world* w, w2_u8 iterations)
{
    if (w == 0) {
        return;
    }
    if (iterations == 0u) {
        iterations = 1u;
    }
    w->solver_iterations = iterations;
}

w2_u32 w2_entity_create(w2_world* w,
                        w2_u16 flags,
                        w2_u16 layer,
                        w2_i32 x,
                        w2_i32 y,
                        w2_i32 halfx,
                        w2_i32 halfy,
                        void* user_data)
{
    w2_i16 idx;

    if (w == 0) {
        return 0u;
    }

    idx = w2_find_slot(w);
    if (idx < 0) {
        w2_log(w, "w2_entity_create: no free slots");
        return 0u;
    }

    if (halfx < 0) {
        halfx = -halfx;
    }
    if (halfy < 0) {
        halfy = -halfy;
    }

    w->ents[idx].id = w->next_id;
    ++w->next_id;
    if (w->next_id == 0u) {
        w->next_id = 1u;
    }

    w->ents[idx].flags = (w2_u16)(flags | (w2_u16)W2_E_ALIVE);
    w->ents[idx].layer = layer;
    w->ents[idx].mask = 0xFFFFu;
    w->ents[idx].pos.x = x;
    w->ents[idx].pos.y = y;
    w->ents[idx].vel.x = 0;
    w->ents[idx].vel.y = 0;
    w->ents[idx].half.x = halfx;
    w->ents[idx].half.y = halfy;
    w->ents[idx].overlap_this_frame = 0u;
    w->ents[idx].touch_mask = 0u;
    w->ents[idx].scratch_stamp = 0u;
    w->ents[idx].user_data = user_data;

    ++w->alive_count;
    w2_mark_grid_dirty(w);
    return w->ents[idx].id;
}

int w2_entity_destroy(w2_world* w, w2_u32 id)
{
    w2_i16 idx;

    if (w == 0) {
        return 0;
    }

    idx = w2_find_index_by_id(w, id);
    if (idx < 0) {
        return 0;
    }

    w->ents[idx].id = 0u;
    w->ents[idx].flags = 0u;
    w->ents[idx].layer = 0u;
    w->ents[idx].mask = 0u;
    w->ents[idx].pos.x = 0;
    w->ents[idx].pos.y = 0;
    w->ents[idx].vel.x = 0;
    w->ents[idx].vel.y = 0;
    w->ents[idx].half.x = 0;
    w->ents[idx].half.y = 0;
    w->ents[idx].overlap_this_frame = 0u;
    w->ents[idx].touch_mask = 0u;
    w->ents[idx].scratch_stamp = 0u;
    w->ents[idx].user_data = 0;

    if (w->alive_count > 0) {
        --w->alive_count;
    }
    w2_mark_grid_dirty(w);
    return 1;
}

w2_entity* w2_entity_get(w2_world* w, w2_u32 id)
{
    w2_i16 idx;

    if (w == 0) {
        return 0;
    }

    idx = w2_find_index_by_id(w, id);
    if (idx < 0) {
        return 0;
    }

    return &w->ents[idx];
}

void w2_entity_set_pos(w2_world* w, w2_u32 id, w2_i32 x, w2_i32 y)
{
    w2_entity* e;

    e = w2_entity_get(w, id);
    if (e == 0) {
        return;
    }

    e->pos.x = x;
    e->pos.y = y;
    w2_mark_grid_dirty(w);
}

void w2_entity_set_vel(w2_world* w, w2_u32 id, w2_i32 vx, w2_i32 vy)
{
    w2_entity* e;

    e = w2_entity_get(w, id);
    if (e == 0) {
        return;
    }

    e->vel.x = vx;
    e->vel.y = vy;
}

void w2_entity_set_half(w2_world* w, w2_u32 id, w2_i32 halfx, w2_i32 halfy)
{
    w2_entity* e;

    e = w2_entity_get(w, id);
    if (e == 0) {
        return;
    }

    if (halfx < 0) {
        halfx = -halfx;
    }
    if (halfy < 0) {
        halfy = -halfy;
    }

    e->half.x = halfx;
    e->half.y = halfy;
    w2_mark_grid_dirty(w);
}

void w2_entity_set_filter(w2_world* w, w2_u32 id, w2_u16 layer, w2_u16 mask)
{
    w2_entity* e;

    e = w2_entity_get(w, id);
    if (e == 0) {
        return;
    }

    e->layer = layer;
    e->mask = mask;
}


static int w2_axis_overlap_y(const w2_entity* a, const w2_entity* b)
{
    w2_i32 a_miny;
    w2_i32 a_maxy;
    w2_i32 b_miny;
    w2_i32 b_maxy;

    a_miny = a->pos.y - a->half.y;
    a_maxy = a->pos.y + a->half.y;
    b_miny = b->pos.y - b->half.y;
    b_maxy = b->pos.y + b->half.y;

    if (a_maxy < b_miny) {
        return 0;
    }
    if (a_miny > b_maxy) {
        return 0;
    }
    return 1;
}

static int w2_axis_overlap_x(const w2_entity* a, const w2_entity* b)
{
    w2_i32 a_minx;
    w2_i32 a_maxx;
    w2_i32 b_minx;
    w2_i32 b_maxx;

    a_minx = a->pos.x - a->half.x;
    a_maxx = a->pos.x + a->half.x;
    b_minx = b->pos.x - b->half.x;
    b_maxx = b->pos.x + b->half.x;

    if (a_maxx < b_minx) {
        return 0;
    }
    if (a_minx > b_maxx) {
        return 0;
    }
    return 1;
}

static int w2_is_blocker_for_move(const w2_entity* mover, const w2_entity* other, w2_u32 ignore_id)
{
    if ((other->flags & (w2_u16)W2_E_ALIVE) == 0u) {
        return 0;
    }
    if (mover->id == other->id) {
        return 0;
    }
    if (other->id == ignore_id) {
        return 0;
    }
    if ((other->flags & (w2_u16)W2_E_NOCLIP) != 0u) {
        return 0;
    }
    if ((other->flags & (w2_u16)W2_E_TRIGGER) != 0u) {
        return 0;
    }
    if ((other->flags & (w2_u16)W2_E_SOLID) == 0u) {
        return 0;
    }
    if ((mover->mask & other->layer) == 0u) {
        return 0;
    }
    if ((other->mask & mover->layer) == 0u) {
        return 0;
    }
    return 1;
}

static int w2_is_blocker_for_overlap(const w2_entity* mover, const w2_entity* other,
                                     w2_u32 ignore_id, int include_oneway)
{
    if ((other->flags & (w2_u16)W2_E_ALIVE) == 0u) {
        return 0;
    }
    if (mover->id == other->id) {
        return 0;
    }
    if (other->id == ignore_id) {
        return 0;
    }
    if ((other->flags & (w2_u16)W2_E_NOCLIP) != 0u) {
        return 0;
    }
    if ((other->flags & (w2_u16)W2_E_TRIGGER) != 0u) {
        return 0;
    }
    if ((other->flags & (w2_u16)W2_E_SOLID) == 0u) {
        return 0;
    }
    if ((mover->mask & other->layer) == 0u) {
        return 0;
    }
    if (!include_oneway && w2_entity_is_oneway(other)) {
        return 0;
    }
    if ((other->mask & mover->layer) == 0u) {
        return 0;
    }
    return 1;
}

static w2_aabb w2_entity_swept_axis_box(const w2_entity* e, w2_i32 delta, int axis_y)
{
    w2_aabb box;

    box = w2_entity_aabb(e);
    if (axis_y) {
        if (delta > 0) {
            box.maxy += delta;
        } else {
            box.miny += delta;
        }
    } else {
        if (delta > 0) {
            box.maxx += delta;
        } else {
            box.minx += delta;
        }
    }
    return box;
}

static w2_i32 w2_entity_move_axis_limit_one(const w2_entity* e, const w2_entity* o,
                                            w2_i32 allowed, w2_i32 delta, int axis_y,
                                            w2_u32 ignore_id)
{
    w2_i32 candidate;

    if (!w2_is_blocker_for_move(e, o, ignore_id)) {
        return allowed;
    }

    if (axis_y) {
        w2_i32 start_bottom;
        w2_i32 end_bottom;
        w2_i32 other_top;
        w2_i32 start_top;
        w2_i32 end_top;
        w2_i32 other_bottom;

        if (!w2_axis_overlap_x(e, o)) {
            return allowed;
        }

        if (w2_entity_is_oneway(o)) {
            if (delta <= 0) {
                return allowed;
            }

            start_bottom = e->pos.y + e->half.y;
            end_bottom = start_bottom + delta;
            other_top = o->pos.y - o->half.y;

            if (start_bottom > (other_top + (w2_i32)W2_ONEWAY_SLOP)) {
                return allowed;
            }
            if (end_bottom < other_top) {
                return allowed;
            }

            candidate = other_top - start_bottom;
            if (candidate < allowed) {
                allowed = candidate;
            }
            return allowed;
        }

        if (delta > 0) {
            start_bottom = e->pos.y + e->half.y;
            end_bottom = start_bottom + delta;
            other_top = o->pos.y - o->half.y;

            if (start_bottom > other_top) {
                return allowed;
            }
            if (end_bottom < other_top) {
                return allowed;
            }

            candidate = other_top - start_bottom;
            if (candidate < allowed) {
                allowed = candidate;
            }
        } else {
            start_top = e->pos.y - e->half.y;
            end_top = start_top + delta;
            other_bottom = o->pos.y + o->half.y;

            if (start_top < other_bottom) {
                return allowed;
            }
            if (end_top > other_bottom) {
                return allowed;
            }

            candidate = other_bottom - start_top;
            if (candidate > allowed) {
                allowed = candidate;
            }
        }
    } else {
        w2_i32 start_right;
        w2_i32 end_right;
        w2_i32 other_left;
        w2_i32 start_left;
        w2_i32 end_left;
        w2_i32 other_right;

        if (!w2_axis_overlap_y(e, o)) {
            return allowed;
        }
        if (w2_entity_is_oneway(o)) {
            return allowed;
        }

        if (delta > 0) {
            start_right = e->pos.x + e->half.x;
            end_right = start_right + delta;
            other_left = o->pos.x - o->half.x;

            if (start_right > other_left) {
                return allowed;
            }
            if (end_right < other_left) {
                return allowed;
            }

            candidate = other_left - start_right;
            if (candidate < allowed) {
                allowed = candidate;
            }
        } else {
            start_left = e->pos.x - e->half.x;
            end_left = start_left + delta;
            other_right = o->pos.x + o->half.x;

            if (start_left < other_right) {
                return allowed;
            }
            if (end_left > other_right) {
                return allowed;
            }

            candidate = other_right - start_left;
            if (candidate > allowed) {
                allowed = candidate;
            }
        }
    }

    return allowed;
}

static w2_i32 w2_entity_move_axis_limit(w2_world* w, const w2_entity* e,
                                        w2_i32 delta, int axis_y, w2_u32 ignore_id)
{
    w2_i32 allowed;

    if (w == 0 || e == 0 || delta == 0) {
        return 0;
    }

    allowed = delta;

    if (w->use_grid != 0u && w2_grid_rebuild_if_needed(w)) {
        w2_aabb search;
        w2_i32 min_cx;
        w2_i32 max_cx;
        w2_i32 min_cy;
        w2_i32 max_cy;
        w2_i32 cx;
        w2_i32 cy;
        w2_u16 stamp;

        search = w2_entity_swept_axis_box(e, delta, axis_y);
        w2_expand_box_for_center_grid(w, &search);
        w2_box_to_cell_range(w, &search, &min_cx, &max_cx, &min_cy, &max_cy);
        stamp = w2_next_scratch_stamp(w);

        for (cy = min_cy; cy <= max_cy; ++cy) {
            for (cx = min_cx; cx <= max_cx; ++cx) {
                w2_i32 cell;
                w2_i16 i;

                cell = w2_grid_cell_index(&w->grid, cx, cy);
                if (cell < 0) {
                    continue;
                }
                for (i = w->grid.cell_head[cell]; i != (w2_i16)-1; i = w->grid.ent_next[i]) {
                    w2_entity* o;

                    o = &w->ents[i];
                    if (o->scratch_stamp == stamp) {
                        continue;
                    }
                    o->scratch_stamp = stamp;
                    allowed = w2_entity_move_axis_limit_one(e, o, allowed, delta, axis_y, ignore_id);
                }
            }
        }
    } else {
        w2_i16 i;

        for (i = 0; i < w->max_ents; ++i) {
            allowed = w2_entity_move_axis_limit_one(e, &w->ents[i], allowed, delta, axis_y, ignore_id);
        }
    }

    if (delta > 0 && allowed < 0) {
        allowed = 0;
    }
    if (delta < 0 && allowed > 0) {
        allowed = 0;
    }

    return allowed;
}

static w2_i32 w2_entity_move_axis_internal_ex(w2_world* w, w2_entity* e, w2_i32 delta,
                                              int axis_y, w2_u32 ignore_id)
{
    w2_i32 allowed;

    if (w == 0 || e == 0 || delta == 0) {
        return 0;
    }

    (void)w2_entity_depenetrate_internal(w, e, ignore_id, (w2_i16)W2_DEFAULT_DEPENETRATE_ITERS);

    allowed = w2_entity_move_axis_limit(w, e, delta, axis_y, ignore_id);

    if (axis_y) {
        e->pos.y += allowed;
        if (allowed != 0) {
            w2_mark_grid_dirty(w);
        }
        if (allowed != delta) {
            e->vel.y = 0;
            if (delta > 0) {
                e->touch_mask = (w2_u8)(e->touch_mask | (w2_u8)W2_T_DOWN);
            } else {
                e->touch_mask = (w2_u8)(e->touch_mask | (w2_u8)W2_T_UP);
            }
        }
    } else {
        e->pos.x += allowed;
        if (allowed != 0) {
            w2_mark_grid_dirty(w);
        }
        if (allowed != delta) {
            e->vel.x = 0;
            if (delta > 0) {
                e->touch_mask = (w2_u8)(e->touch_mask | (w2_u8)W2_T_RIGHT);
            } else {
                e->touch_mask = (w2_u8)(e->touch_mask | (w2_u8)W2_T_LEFT);
            }
        }
    }

    return allowed;
}

static w2_i32 w2_entity_move_axis_internal(w2_world* w, w2_entity* e, w2_i32 delta, int axis_y)
{
    return w2_entity_move_axis_internal_ex(w, e, delta, axis_y, 0u);
}

static void w2_world_begin_frame(w2_world* w)
{
    w2_i16 i;
    for (i = 0; i < w->max_ents; ++i) {
        if ((w->ents[i].flags & (w2_u16)W2_E_ALIVE) == 0u) {
            continue;
        }
        w->ents[i].overlap_this_frame = 0u;
        w->ents[i].touch_mask = 0u;
    }
}

static void w2_world_collide_current(w2_world* w)
{
    if (w->use_grid != 0u && w2_grid_rebuild_if_needed(w)) {
        w2_world_collide_grid(w);
    } else {
        w2_world_collide_naive(w);
    }
}

static void w2_world_step_internal(w2_world* w, w2_i32 dt)
{
    w2_i16 i;
    w2_i16 iter;
    w2_entity* e;
    int moved_any;

    moved_any = 0;
    for (i = 0; i < w->max_ents; ++i) {
        e = &w->ents[i];
        if ((e->flags & (w2_u16)W2_E_ALIVE) == 0u) {
            continue;
        }
        if ((e->flags & (w2_u16)W2_E_STATIC) != 0u) {
            continue;
        }

        if (e->vel.x != 0 || e->vel.y != 0) {
            moved_any = 1;
        }
        e->pos.x += (e->vel.x * dt);
        e->pos.y += (e->vel.y * dt);
    }

    if (moved_any || dt == 0) {
        w2_mark_grid_dirty(w);
    }

    for (iter = 0; iter < (w2_i16)w->solver_iterations; ++iter) {
        if (iter > 0 && w->use_grid != 0u && w->grid_dirty == 0u) {
            break;
        }
        w2_world_collide_current(w);
    }
}

void w2_world_step(w2_world* w, w2_i32 dt)
{
    if (w == 0) {
        return;
    }

    w2_world_begin_frame(w);
    w2_world_step_internal(w, dt);
}

void w2_world_step_substeps(w2_world* w, w2_i32 dt, w2_i32 steps)
{
    w2_i32 base_dt;
    w2_i32 rem;
    w2_i32 i;

    if (w == 0) {
        return;
    }

    w2_world_begin_frame(w);

    if (steps <= 1 || dt == 0) {
        w2_world_step_internal(w, dt);
        return;
    }

    base_dt = dt / steps;
    rem = dt % steps;

    for (i = 0; i < steps; ++i) {
        w2_i32 cur_dt;

        cur_dt = base_dt;
        if (rem > 0) {
            ++cur_dt;
            --rem;
        } else if (rem < 0) {
            --cur_dt;
            ++rem;
        }

        if (cur_dt != 0) {
            w2_world_step_internal(w, cur_dt);
        } else {
            w2_world_collide_current(w);
        }
    }
}


w2_i32 w2_entity_move_x(w2_world* w, w2_u32 id, w2_i32 dx)
{
    w2_entity* e;

    e = w2_entity_get(w, id);
    if (e == 0) {
        return 0;
    }
    if ((e->flags & (w2_u16)W2_E_ALIVE) == 0u) {
        return 0;
    }
    if ((e->flags & (w2_u16)W2_E_STATIC) != 0u) {
        return 0;
    }

    return w2_entity_move_axis_internal(w, e, dx, 0);
}

w2_i32 w2_entity_move_y(w2_world* w, w2_u32 id, w2_i32 dy)
{
    w2_entity* e;

    e = w2_entity_get(w, id);
    if (e == 0) {
        return 0;
    }
    if ((e->flags & (w2_u16)W2_E_ALIVE) == 0u) {
        return 0;
    }
    if ((e->flags & (w2_u16)W2_E_STATIC) != 0u) {
        return 0;
    }

    return w2_entity_move_axis_internal(w, e, dy, 1);
}

void w2_entity_move_and_slide(w2_world* w, w2_u32 id, w2_i32 dx, w2_i32 dy, w2_move_result* out_result)
{
    w2_move_result local_result;

    local_result.requested_x = dx;
    local_result.requested_y = dy;
    local_result.moved_x = 0;
    local_result.moved_y = 0;
    local_result.hit_mask = 0u;

    if (w == 0) {
        if (out_result != 0) {
            *out_result = local_result;
        }
        return;
    }

    local_result.moved_x = w2_entity_move_x(w, id, dx);
    local_result.moved_y = w2_entity_move_y(w, id, dy);

    {
        w2_entity* e;
        e = w2_entity_get(w, id);
        if (e != 0) {
            local_result.hit_mask = e->touch_mask;
        }
    }

    if (out_result != 0) {
        *out_result = local_result;
    }
}

int w2_world_query_aabb(w2_world* w, const w2_aabb* box, w2_u16 layer_mask, w2_u32 ignore_id, w2_u32* out_ids, w2_i16 max_out)
{
    w2_i16 count;

    if (w == 0 || box == 0 || out_ids == 0 || max_out <= 0) {
        return 0;
    }

    count = 0;
    if (w->use_grid != 0u && w2_grid_rebuild_if_needed(w)) {
        w2_aabb search;
        w2_i32 min_cx;
        w2_i32 max_cx;
        w2_i32 min_cy;
        w2_i32 max_cy;
        w2_i32 cx;
        w2_i32 cy;
        w2_u16 stamp;

        search = *box;
        w2_expand_box_for_center_grid(w, &search);
        w2_box_to_cell_range(w, &search, &min_cx, &max_cx, &min_cy, &max_cy);
        stamp = w2_next_scratch_stamp(w);

        for (cy = min_cy; cy <= max_cy; ++cy) {
            for (cx = min_cx; cx <= max_cx; ++cx) {
                w2_i32 cell;
                w2_i16 i;

                cell = w2_grid_cell_index(&w->grid, cx, cy);
                if (cell < 0) {
                    continue;
                }
                for (i = w->grid.cell_head[cell]; i != (w2_i16)-1; i = w->grid.ent_next[i]) {
                    w2_entity* e;
                    w2_aabb eb;

                    e = &w->ents[i];
                    if (e->scratch_stamp == stamp) {
                        continue;
                    }
                    e->scratch_stamp = stamp;
                    if ((e->flags & (w2_u16)W2_E_ALIVE) == 0u) {
                        continue;
                    }
                    if (e->id == ignore_id) {
                        continue;
                    }
                    if (layer_mask != 0u && (e->layer & layer_mask) == 0u) {
                        continue;
                    }

                    eb = w2_entity_aabb(e);
                    if (!w2_aabb_overlap(box, &eb)) {
                        continue;
                    }

                    out_ids[count] = e->id;
                    ++count;
                    if (count >= max_out) {
                        return (int)count;
                    }
                }
            }
        }
        return (int)count;
    }

    {
        w2_i16 i;

        for (i = 0; i < w->max_ents; ++i) {
            w2_entity* e;
            w2_aabb eb;

            e = &w->ents[i];
            if ((e->flags & (w2_u16)W2_E_ALIVE) == 0u) {
                continue;
            }
            if (e->id == ignore_id) {
                continue;
            }
            if (layer_mask != 0u && (e->layer & layer_mask) == 0u) {
                continue;
            }

            eb = w2_entity_aabb(e);
            if (!w2_aabb_overlap(box, &eb)) {
                continue;
            }

            out_ids[count] = e->id;
            ++count;
            if (count >= max_out) {
                break;
            }
        }
    }

    return (int)count;
}

int w2_world_raycast(w2_world* w, w2_i32 x, w2_i32 y, w2_i32 dx, w2_i32 dy, w2_u16 layer_mask, w2_u32 ignore_id, w2_raycast_hit* out_hit)
{
    int found;
    w2_i32 best_num;
    w2_i32 best_den;
    w2_raycast_hit best;

    if (w == 0 || out_hit == 0) {
        return 0;
    }

    found = 0;
    best_num = 0;
    best_den = 1;

    if (w->use_grid != 0u && w2_grid_rebuild_if_needed(w)) {
        w2_aabb search;
        w2_i32 end_x;
        w2_i32 end_y;
        w2_i32 min_cx;
        w2_i32 max_cx;
        w2_i32 min_cy;
        w2_i32 max_cy;
        w2_i32 cx;
        w2_i32 cy;
        w2_u16 stamp;

        end_x = x + dx;
        end_y = y + dy;
        search.minx = w2_min_i32(x, end_x);
        search.maxx = w2_max_i32(x, end_x);
        search.miny = w2_min_i32(y, end_y);
        search.maxy = w2_max_i32(y, end_y);
        w2_expand_box_for_center_grid(w, &search);
        w2_box_to_cell_range(w, &search, &min_cx, &max_cx, &min_cy, &max_cy);
        stamp = w2_next_scratch_stamp(w);

        for (cy = min_cy; cy <= max_cy; ++cy) {
            for (cx = min_cx; cx <= max_cx; ++cx) {
                w2_i32 cell;
                w2_i16 i;

                cell = w2_grid_cell_index(&w->grid, cx, cy);
                if (cell < 0) {
                    continue;
                }
                for (i = w->grid.cell_head[cell]; i != (w2_i16)-1; i = w->grid.ent_next[i]) {
                    w2_entity* e;
                    w2_aabb b;
                    w2_i32 t_num;
                    w2_i32 t_den;
                    w2_i32 nx;
                    w2_i32 ny;

                    e = &w->ents[i];
                    if (e->scratch_stamp == stamp) {
                        continue;
                    }
                    e->scratch_stamp = stamp;
                    if ((e->flags & (w2_u16)W2_E_ALIVE) == 0u) {
                        continue;
                    }
                    if (e->id == ignore_id) {
                        continue;
                    }
                    if ((e->flags & (w2_u16)W2_E_NOCLIP) != 0u) {
                        continue;
                    }
                    if (layer_mask != 0u && (e->layer & layer_mask) == 0u) {
                        continue;
                    }

                    b = w2_entity_aabb(e);
                    if (!w2_raycast_aabb_single(x, y, dx, dy, &b, &t_num, &t_den, &nx, &ny)) {
                        continue;
                    }

                    if (!found || w2_frac_lt(t_num, t_den, best_num, best_den)) {
                        best.id = e->id;
                        best.t_num = t_num;
                        best.t_den = t_den;
                        best.nx = nx;
                        best.ny = ny;
                        best.x = x + (dx * t_num) / t_den;
                        best.y = y + (dy * t_num) / t_den;
                        best_num = t_num;
                        best_den = t_den;
                        found = 1;
                    }
                }
            }
        }
    } else {
        w2_i16 i;

        for (i = 0; i < w->max_ents; ++i) {
            w2_entity* e;
            w2_aabb b;
            w2_i32 t_num;
            w2_i32 t_den;
            w2_i32 nx;
            w2_i32 ny;

            e = &w->ents[i];
            if ((e->flags & (w2_u16)W2_E_ALIVE) == 0u) {
                continue;
            }
            if (e->id == ignore_id) {
                continue;
            }
            if ((e->flags & (w2_u16)W2_E_NOCLIP) != 0u) {
                continue;
            }
            if (layer_mask != 0u && (e->layer & layer_mask) == 0u) {
                continue;
            }

            b = w2_entity_aabb(e);
            if (!w2_raycast_aabb_single(x, y, dx, dy, &b, &t_num, &t_den, &nx, &ny)) {
                continue;
            }

            if (!found || w2_frac_lt(t_num, t_den, best_num, best_den)) {
                best.id = e->id;
                best.t_num = t_num;
                best.t_den = t_den;
                best.nx = nx;
                best.ny = ny;
                best.x = x + (dx * t_num) / t_den;
                best.y = y + (dy * t_num) / t_den;
                best_num = t_num;
                best_den = t_den;
                found = 1;
            }
        }
    }

    if (found) {
        *out_hit = best;
        return 1;
    }
    return 0;
}

static int w2_entity_depenetrate_pick(const w2_entity* e, const w2_entity* o,
                                      w2_i32* out_dx, w2_i32* out_dy)
{
    w2_aabb A;
    w2_aabb B;
    w2_i32 move_l;
    w2_i32 move_r;
    w2_i32 move_d;
    w2_i32 move_u;
    w2_i32 best;
    w2_i32 dx;
    w2_i32 dy;

    A = w2_entity_aabb(e);
    B = w2_entity_aabb(o);
    if (!w2_aabb_penetrating(&A, &B)) {
        return 0;
    }

    move_l = B.minx - A.maxx;
    move_r = B.maxx - A.minx;
    move_d = B.miny - A.maxy;
    move_u = B.maxy - A.miny;

    best = w2_abs_i32(move_l);
    dx = move_l;
    dy = 0;
    if (w2_abs_i32(move_r) < best) {
        best = w2_abs_i32(move_r);
        dx = move_r;
        dy = 0;
    }
    if (w2_abs_i32(move_d) < best) {
        best = w2_abs_i32(move_d);
        dx = 0;
        dy = move_d;
    }
    if (w2_abs_i32(move_u) < best) {
        dx = 0;
        dy = move_u;
    }

    *out_dx = dx;
    *out_dy = dy;
    return 1;
}

static int w2_entity_depenetrate_internal(w2_world* w, w2_entity* e,
                                          w2_u32 ignore_id, w2_i16 max_iterations)
{
    w2_i16 iter;
    int moved_any;

    if (w == 0 || e == 0 || max_iterations <= 0) {
        return 0;
    }

    moved_any = 0;
    for (iter = 0; iter < max_iterations; ++iter) {
        int found;
        w2_i32 best_dx;
        w2_i32 best_dy;
        w2_i32 best_mag;

        found = 0;
        best_dx = 0;
        best_dy = 0;
        best_mag = 0;

        if (w->use_grid != 0u && w2_grid_rebuild_if_needed(w)) {
            w2_aabb search;
            w2_i32 min_cx;
            w2_i32 max_cx;
            w2_i32 min_cy;
            w2_i32 max_cy;
            w2_i32 cx;
            w2_i32 cy;
            w2_u16 stamp;

            search = w2_entity_aabb(e);
            w2_expand_box_for_center_grid(w, &search);
            w2_box_to_cell_range(w, &search, &min_cx, &max_cx, &min_cy, &max_cy);
            stamp = w2_next_scratch_stamp(w);

            for (cy = min_cy; cy <= max_cy; ++cy) {
                for (cx = min_cx; cx <= max_cx; ++cx) {
                    w2_i32 cell;
                    w2_i16 i;

                    cell = w2_grid_cell_index(&w->grid, cx, cy);
                    if (cell < 0) {
                        continue;
                    }
                    for (i = w->grid.cell_head[cell]; i != (w2_i16)-1; i = w->grid.ent_next[i]) {
                        w2_entity* o;
                        w2_i32 cand_dx;
                        w2_i32 cand_dy;
                        w2_i32 cand_mag;

                        o = &w->ents[i];
                        if (o->scratch_stamp == stamp) {
                            continue;
                        }
                        o->scratch_stamp = stamp;
                        if (!w2_is_blocker_for_overlap(e, o, ignore_id, 0)) {
                            continue;
                        }
                        if (!w2_entity_depenetrate_pick(e, o, &cand_dx, &cand_dy)) {
                            continue;
                        }
                        cand_mag = w2_abs_i32(cand_dx) + w2_abs_i32(cand_dy);
                        if (!found || cand_mag < best_mag) {
                            best_dx = cand_dx;
                            best_dy = cand_dy;
                            best_mag = cand_mag;
                            found = 1;
                        }
                    }
                }
            }
        } else {
            w2_i16 i;

            for (i = 0; i < w->max_ents; ++i) {
                w2_entity* o;
                w2_i32 cand_dx;
                w2_i32 cand_dy;
                w2_i32 cand_mag;

                o = &w->ents[i];
                if (!w2_is_blocker_for_overlap(e, o, ignore_id, 0)) {
                    continue;
                }
                if (!w2_entity_depenetrate_pick(e, o, &cand_dx, &cand_dy)) {
                    continue;
                }
                cand_mag = w2_abs_i32(cand_dx) + w2_abs_i32(cand_dy);
                if (!found || cand_mag < best_mag) {
                    best_dx = cand_dx;
                    best_dy = cand_dy;
                    best_mag = cand_mag;
                    found = 1;
                }
            }
        }

        if (!found) {
            break;
        }

        e->pos.x += best_dx;
        e->pos.y += best_dy;
        w2_mark_touch(e, best_dx, best_dy);
        w2_mark_grid_dirty(w);
        moved_any = 1;
    }

    return moved_any;
}

void w2_entity_move_platform(w2_world* w, w2_u32 id, w2_i32 dx, w2_i32 dy, int carry_riders)
{
    w2_entity* p;

    p = w2_entity_get(w, id);
    if (w == 0 || p == 0) {
        return;
    }

    if ((p->flags & (w2_u16)W2_E_ALIVE) == 0u) {
        return;
    }
    if (!w2_entity_is_platform(p)) {
        return;
    }
    if (dx == 0 && dy == 0) {
        return;
    }

    if (carry_riders) {
        w2_u16 stamp;
        w2_i16 i;

        stamp = w2_next_scratch_stamp(w);
        for (i = 0; i < w->max_ents; ++i) {
            w2_entity* e;

            e = &w->ents[i];
            if ((e->flags & (w2_u16)W2_E_ALIVE) == 0u) {
                continue;
            }
            if (e->id == p->id) {
                continue;
            }
            if ((e->flags & (w2_u16)W2_E_STATIC) != 0u) {
                continue;
            }
            if ((e->mask & p->layer) == 0u) {
                continue;
            }
            if (!w2_entity_is_riding(e, p)) {
                continue;
            }
            e->scratch_stamp = stamp;
        }

        p->pos.x += dx;
        p->pos.y += dy;
        w2_mark_grid_dirty(w);

        for (i = 0; i < w->max_ents; ++i) {
            w2_entity* e;

            e = &w->ents[i];
            if (e->scratch_stamp != stamp) {
                continue;
            }

            if (dx != 0) {
                (void)w2_entity_move_axis_internal_ex(w, e, dx, 0, p->id);
            }
            if (dy != 0) {
                (void)w2_entity_move_axis_internal_ex(w, e, dy, 1, p->id);
            }
            (void)w2_entity_depenetrate_internal(w, e, p->id, (w2_i16)W2_DEFAULT_DEPENETRATE_ITERS);
        }
        return;
    }

    p->pos.x += dx;
    p->pos.y += dy;
    w2_mark_grid_dirty(w);
}

int w2_entity_depenetrate(w2_world* w, w2_u32 id, w2_i16 max_iterations)
{
    w2_entity* e;

    e = w2_entity_get(w, id);
    if (e == 0) {
        return 0;
    }
    if ((e->flags & (w2_u16)W2_E_ALIVE) == 0u) {
        return 0;
    }
    if ((e->flags & (w2_u16)W2_E_STATIC) != 0u) {
        return 0;
    }
    if (max_iterations <= 0) {
        max_iterations = (w2_i16)W2_DEFAULT_DEPENETRATE_ITERS;
    }

    return w2_entity_depenetrate_internal(w, e, 0u, max_iterations);
}

void w2_character_step(w2_world* w, w2_u32 id, w2_i32 wish_dx, w2_i32* inout_vy, const w2_character_cfg* cfg, w2_character_state* out_state)
{
    w2_character_cfg local_cfg;
    w2_character_state local_state;
    w2_entity* e;
    w2_i32 vy;

    local_cfg.gravity = 1;
    local_cfg.max_fall = 16;
    local_cfg.snap_down = 1;

    if (cfg != 0) {
        local_cfg = *cfg;
    }

    local_state.grounded = 0u;
    local_state.hit_wall = 0u;
    local_state.hit_ceiling = 0u;
    local_state.move.requested_x = wish_dx;
    local_state.move.requested_y = 0;
    local_state.move.moved_x = 0;
    local_state.move.moved_y = 0;
    local_state.move.hit_mask = 0u;

    if (w == 0 || inout_vy == 0) {
        if (out_state != 0) {
            *out_state = local_state;
        }
        return;
    }

    e = w2_entity_get(w, id);
    if (e == 0) {
        if (out_state != 0) {
            *out_state = local_state;
        }
        return;
    }

    e->touch_mask = 0u;
    (void)w2_entity_depenetrate_internal(w, e, 0u, (w2_i16)W2_DEFAULT_DEPENETRATE_ITERS);

    vy = *inout_vy + local_cfg.gravity;
    if (vy > local_cfg.max_fall) {
        vy = local_cfg.max_fall;
    }

    w2_entity_move_and_slide(w, id, wish_dx, vy, &local_state.move);

    if ((e->touch_mask & (w2_u8)W2_T_DOWN) != 0u) {
        local_state.grounded = 1u;
        vy = 0;
    } else if (local_cfg.snap_down > 0) {
        w2_i32 snap;

        snap = w2_entity_move_y(w, id, local_cfg.snap_down);
        if (snap != local_cfg.snap_down) {
            local_state.grounded = 1u;
            vy = 0;
        } else {
            w2_entity_move_y(w, id, -snap);
        }
    }

    if ((e->touch_mask & ((w2_u8)W2_T_LEFT | (w2_u8)W2_T_RIGHT)) != 0u) {
        local_state.hit_wall = 1u;
    }
    if ((e->touch_mask & (w2_u8)W2_T_UP) != 0u) {
        local_state.hit_ceiling = 1u;
        if (vy < 0) {
            vy = 0;
        }
    }

    local_state.move.hit_mask = e->touch_mask;
    *inout_vy = vy;

    if (out_state != 0) {
        *out_state = local_state;
    }
}
