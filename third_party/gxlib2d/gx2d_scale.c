/*
 * PinkRose C Engine - gx2_scale2d
 * CC0 1.0 Universal (Public Domain)
 * Autor: Miguel Ángel Quiroz Aveleyra
 */

#include "gx2d_scale.h"
#include "math_helpers/gx2d_math.h"

/* -------------------------------------------------------------------------
 * Inicialización
 * ------------------------------------------------------------------------- */

void gx2_scale2d_init_identity(gx2_scale2d *s)
{
    if (s == 0) {
        return;
    }

    s->sx = (gx2_real)1.0;
    s->sy = (gx2_real)1.0;
}

void gx2_scale2d_init(gx2_scale2d *s, gx2_real sx, gx2_real sy)
{
    if (s == 0) {
        return;
    }

    s->sx = sx;
    s->sy = sy;
}

void gx2_scale2d_set(gx2_scale2d *s, gx2_real sx, gx2_real sy)
{
    if (s == 0) {
        return;
    }

    s->sx = sx;
    s->sy = sy;
}

void gx2_scale2d_set_uniform(gx2_scale2d *s, gx2_real k)
{
    if (s == 0) {
        return;
    }

    s->sx = k;
    s->sy = k;
}

void gx2_scale2d_scale_by(gx2_scale2d *s, gx2_real k)
{
    if (s == 0) {
        return;
    }

    s->sx *= k;
    s->sy *= k;
}

int gx2_scale2d_is_uniform(const gx2_scale2d *s, gx2_real eps)
{
    if (s == 0) {
        return 0;
    }

    return gx2d_almost_equal(s->sx, s->sy, eps);
}

int gx2_scale2d_is_invertible(const gx2_scale2d *s)
{
    if (s == 0) {
        return 0;
    }

    return gx2d_abs(s->sx) > (gx2_real)GX2D_EPSILON
        && gx2d_abs(s->sy) > (gx2_real)GX2D_EPSILON;
}

void gx2_scale2d_compose(gx2_scale2d *dst,
                         const gx2_scale2d *a,
                         const gx2_scale2d *b)
{
    if (dst == 0 || a == 0 || b == 0) {
        return;
    }

    dst->sx = a->sx * b->sx;
    dst->sy = a->sy * b->sy;
}

int gx2_scale2d_invert(gx2_scale2d *dst, const gx2_scale2d *src)
{
    if (dst == 0 || src == 0) {
        return 0;
    }

    if (!gx2_scale2d_is_invertible(src)) {
        return 0;
    }

    dst->sx = (gx2_real)1.0 / src->sx;
    dst->sy = (gx2_real)1.0 / src->sy;
    return 1;
}

/* -------------------------------------------------------------------------
 * Aplicación
 * ------------------------------------------------------------------------- */

void gx2_scale2d_apply_size(const gx2_scale2d *s,
                            gx2_real w, gx2_real h,
                            gx2_real *out_w, gx2_real *out_h)
{
    if (s == 0 || out_w == 0 || out_h == 0) {
        return;
    }

    *out_w = w * s->sx;
    *out_h = h * s->sy;
}

void gx2_scale2d_apply_point(const gx2_scale2d *s,
                             gx2_real x, gx2_real y,
                             gx2_real *out_x, gx2_real *out_y)
{
    if (s == 0 || out_x == 0 || out_y == 0) {
        return;
    }

    *out_x = x * s->sx;
    *out_y = y * s->sy;
}

int gx2_scale2d_apply_inverse_point(const gx2_scale2d *s,
                                    gx2_real x, gx2_real y,
                                    gx2_real *out_x, gx2_real *out_y)
{
    if (s == 0 || out_x == 0 || out_y == 0) {
        return 0;
    }

    if (!gx2_scale2d_is_invertible(s)) {
        return 0;
    }

    *out_x = x / s->sx;
    *out_y = y / s->sy;
    return 1;
}

void gx2_scale2d_apply_vec2(const gx2_scale2d *s,
                            struct gx2_vec2 *v)
{
    if (s == 0 || v == 0) {
        return;
    }

    v->x *= s->sx;
    v->y *= s->sy;
}

int gx2_scale2d_apply_inverse_vec2(const gx2_scale2d *s,
                                   struct gx2_vec2 *v)
{
    if (s == 0 || v == 0) {
        return 0;
    }

    if (!gx2_scale2d_is_invertible(s)) {
        return 0;
    }

    v->x /= s->sx;
    v->y /= s->sy;
    return 1;
}
