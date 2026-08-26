/*
 * PinkRose C Engine - gx2d_math
 * CC0 1.0 Universal (Public Domain)
 * Autor: Miguel Ángel Quiroz Aveleyra
 */

#include "gx2d_math.h"
#include <math.h>

/* -------------------------------------------------------------------------
 * Funciones escalares
 * ------------------------------------------------------------------------- */

gx2_real gx2d_deg_to_rad(gx2_real deg)
{
    return deg * (GX2_PI / (gx2_real)180.0);
}

gx2_real gx2d_rad_to_deg(gx2_real rad)
{
    return rad * ((gx2_real)180.0 / GX2_PI);
}

gx2_real gx2d_angle_normalize_rad(gx2_real rad)
{
    gx2_real two_pi;

    two_pi = GX2_TWO_PI;
    rad = (gx2_real)fmod((double)rad, (double)two_pi);

    if (rad > GX2_PI) {
        rad -= two_pi;
    } else if (rad < -GX2_PI) {
        rad += two_pi;
    }

    return rad;
}

gx2_real gx2d_clamp(gx2_real v, gx2_real min_v, gx2_real max_v)
{
    if (min_v > max_v) {
        gx2_real tmp;
        tmp = min_v;
        min_v = max_v;
        max_v = tmp;
    }

    if (v < min_v) {
        return min_v;
    }
    if (v > max_v) {
        return max_v;
    }
    return v;
}

gx2_real gx2d_min(gx2_real a, gx2_real b)
{
    return (a < b) ? a : b;
}

gx2_real gx2d_max(gx2_real a, gx2_real b)
{
    return (a > b) ? a : b;
}

gx2_real gx2d_wrap_range(gx2_real value, gx2_real min_v, gx2_real max_v)
{
    gx2_real span;
    gx2_real local;

    if (max_v < min_v) {
        gx2_real tmp;
        tmp = min_v;
        min_v = max_v;
        max_v = tmp;
    }

    span = max_v - min_v;
    if (span <= (gx2_real)0.0) {
        return min_v;
    }

    local = (gx2_real)fmod((double)(value - min_v), (double)span);
    if (local < (gx2_real)0.0) {
        local += span;
    }

    return min_v + local;
}

gx2_real gx2d_lerp(gx2_real a, gx2_real b, gx2_real t)
{
    return a + (b - a) * t;
}

gx2_real gx2d_abs(gx2_real v)
{
    return (v < (gx2_real)0.0) ? -v : v;
}

gx2_real gx2d_sign(gx2_real v)
{
    if (v > (gx2_real)0.0) {
        return (gx2_real)1.0;
    } else if (v < (gx2_real)0.0) {
        return (gx2_real)-1.0;
    }
    return (gx2_real)0.0;
}

int gx2d_almost_equal(gx2_real a, gx2_real b, gx2_real eps)
{
    gx2_real diff;

    if (eps <= (gx2_real)0.0) {
        eps = (gx2_real)GX2D_EPSILON;
    }

    diff = gx2d_abs(a - b);
    return (diff <= eps) ? 1 : 0;
}

/* -------------------------------------------------------------------------
 * Operaciones sobre gx2_vec2
 * ------------------------------------------------------------------------- */

void gx2d_vec2_set(struct gx2_vec2 *v, gx2_real x, gx2_real y)
{
    if (v == 0) {
        return;
    }

    v->x = x;
    v->y = y;
}

void gx2d_vec2_copy(struct gx2_vec2 *dst, const struct gx2_vec2 *src)
{
    if (dst == 0 || src == 0) {
        return;
    }

    dst->x = src->x;
    dst->y = src->y;
}

void gx2d_vec2_zero(struct gx2_vec2 *v)
{
    if (v == 0) {
        return;
    }

    v->x = (gx2_real)0.0;
    v->y = (gx2_real)0.0;
}

void gx2d_vec2_add(struct gx2_vec2 *dst,
                   const struct gx2_vec2 *a,
                   const struct gx2_vec2 *b)
{
    if (dst == 0 || a == 0 || b == 0) {
        return;
    }

    dst->x = a->x + b->x;
    dst->y = a->y + b->y;
}

void gx2d_vec2_sub(struct gx2_vec2 *dst,
                   const struct gx2_vec2 *a,
                   const struct gx2_vec2 *b)
{
    if (dst == 0 || a == 0 || b == 0) {
        return;
    }

    dst->x = a->x - b->x;
    dst->y = a->y - b->y;
}

void gx2d_vec2_scale(struct gx2_vec2 *dst,
                     const struct gx2_vec2 *v,
                     gx2_real s)
{
    if (dst == 0 || v == 0) {
        return;
    }

    dst->x = v->x * s;
    dst->y = v->y * s;
}

gx2_real gx2d_vec2_dot(const struct gx2_vec2 *a,
                       const struct gx2_vec2 *b)
{
    if (a == 0 || b == 0) {
        return (gx2_real)0.0;
    }

    return a->x * b->x + a->y * b->y;
}

gx2_real gx2d_vec2_length_sq(const struct gx2_vec2 *v)
{
    if (v == 0) {
        return (gx2_real)0.0;
    }

    return v->x * v->x + v->y * v->y;
}

gx2_real gx2d_vec2_length(const struct gx2_vec2 *v)
{
    gx2_real len_sq;

    len_sq = gx2d_vec2_length_sq(v);
    if (len_sq <= (gx2_real)0.0) {
        return (gx2_real)0.0;
    }

    return (gx2_real)sqrt((double)len_sq);
}

gx2_real gx2d_vec2_distance_sq(const struct gx2_vec2 *a,
                               const struct gx2_vec2 *b)
{
    struct gx2_vec2 tmp;

    if (a == 0 || b == 0) {
        return (gx2_real)0.0;
    }

    tmp.x = a->x - b->x;
    tmp.y = a->y - b->y;

    return gx2d_vec2_length_sq(&tmp);
}

gx2_real gx2d_vec2_distance(const struct gx2_vec2 *a,
                            const struct gx2_vec2 *b)
{
    gx2_real d_sq;

    d_sq = gx2d_vec2_distance_sq(a, b);
    if (d_sq <= (gx2_real)0.0) {
        return (gx2_real)0.0;
    }

    return (gx2_real)sqrt((double)d_sq);
}

void gx2d_vec2_normalize(struct gx2_vec2 *v, gx2_real eps)
{
    gx2_real len;

    if (v == 0) {
        return;
    }

    if (eps <= (gx2_real)0.0) {
        eps = (gx2_real)GX2D_EPSILON;
    }

    len = gx2d_vec2_length(v);
    if (len < eps) {
        v->x = (gx2_real)0.0;
        v->y = (gx2_real)0.0;
        return;
    }

    v->x /= len;
    v->y /= len;
}

void gx2d_vec2_lerp(struct gx2_vec2 *dst,
                    const struct gx2_vec2 *a,
                    const struct gx2_vec2 *b,
                    gx2_real t)
{
    if (dst == 0 || a == 0 || b == 0) {
        return;
    }

    dst->x = gx2d_lerp(a->x, b->x, t);
    dst->y = gx2d_lerp(a->y, b->y, t);
}

void gx2d_vec2_limit_length(struct gx2_vec2 *v,
                            gx2_real max_len)
{
    gx2_real len;

    if (v == 0) {
        return;
    }

    if (max_len <= (gx2_real)0.0) {
        v->x = (gx2_real)0.0;
        v->y = (gx2_real)0.0;
        return;
    }

    len = gx2d_vec2_length(v);
    if (len <= max_len) {
        return;
    }

    if (len > (gx2_real)0.0) {
        gx2_real k;
        k = max_len / len;
        v->x *= k;
        v->y *= k;
    }
}

int gx2d_vec2_almost_equal(const struct gx2_vec2 *a,
                           const struct gx2_vec2 *b,
                           gx2_real eps)
{
    if (a == 0 || b == 0) {
        return 0;
    }

    return gx2d_almost_equal(a->x, b->x, eps)
        && gx2d_almost_equal(a->y, b->y, eps);
}
