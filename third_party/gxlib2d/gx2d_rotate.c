/*
 * PinkRose C Engine - gx2_rotate2d
 * CC0 1.0 Universal (Public Domain)
 * Autor: Miguel Ángel Quiroz Aveleyra
 */

#include "gx2d_rotate.h"
#include "math_helpers/gx2d_math.h"
#include <math.h>

/* -------------------------------------------------------------------------
 * Helpers internos
 * ------------------------------------------------------------------------- */

static void gx2_rotate2d_normalize_basis(gx2_rotate2d *r)
{
    gx2_real len_sq;
    gx2_real len;

    if (r == 0) {
        return;
    }

    len_sq = r->cos_a * r->cos_a + r->sin_a * r->sin_a;
    if (len_sq <= (gx2_real)(GX2D_EPSILON * GX2D_EPSILON)) {
        r->cos_a = (gx2_real)1.0;
        r->sin_a = (gx2_real)0.0;
        return;
    }

    len = (gx2_real)sqrt((double)len_sq);
    r->cos_a /= len;
    r->sin_a /= len;
}

static void gx2_rotate2d_set_angle_internal(gx2_rotate2d *r,
                                            gx2_real radians)
{
    gx2_real norm;

    if (r == 0) {
        return;
    }

    norm = gx2d_angle_normalize_rad(radians);
    r->cos_a = (gx2_real)cos((double)norm);
    r->sin_a = (gx2_real)sin((double)norm);
}

/* -------------------------------------------------------------------------
 * Inicialización
 * ------------------------------------------------------------------------- */

void gx2_rotate2d_init_identity(gx2_rotate2d *r)
{
    if (r == 0) {
        return;
    }

    r->cos_a = (gx2_real)1.0;
    r->sin_a = (gx2_real)0.0;
}

void gx2_rotate2d_init_rad(gx2_rotate2d *r, gx2_real radians)
{
    gx2_rotate2d_set_angle_internal(r, radians);
}

void gx2_rotate2d_init_deg(gx2_rotate2d *r, gx2_real degrees)
{
    gx2_real rad;

    rad = gx2d_deg_to_rad(degrees);
    gx2_rotate2d_set_angle_internal(r, rad);
}

void gx2_rotate2d_set_basis(gx2_rotate2d *r,
                            gx2_real cos_a,
                            gx2_real sin_a)
{
    if (r == 0) {
        return;
    }

    r->cos_a = cos_a;
    r->sin_a = sin_a;
    gx2_rotate2d_normalize_basis(r);
}

/* -------------------------------------------------------------------------
 * Rotación
 * ------------------------------------------------------------------------- */

void gx2_rotate2d_set_rotation_rad(gx2_rotate2d *r, gx2_real radians)
{
    gx2_rotate2d_set_angle_internal(r, radians);
}

void gx2_rotate2d_set_rotation_deg(gx2_rotate2d *r, gx2_real degrees)
{
    gx2_real rad;

    rad = gx2d_deg_to_rad(degrees);
    gx2_rotate2d_set_angle_internal(r, rad);
}

void gx2_rotate2d_add_rotation_rad(gx2_rotate2d *r, gx2_real delta_radians)
{
    gx2_real angle;

    if (r == 0) {
        return;
    }

    angle = gx2_rotate2d_get_angle(r);
    angle += delta_radians;

    gx2_rotate2d_set_angle_internal(r, angle);
}

void gx2_rotate2d_add_rotation_deg(gx2_rotate2d *r, gx2_real delta_degrees)
{
    gx2_real delta_rad;

    if (r == 0) {
        return;
    }

    delta_rad = gx2d_deg_to_rad(delta_degrees);
    gx2_rotate2d_add_rotation_rad(r, delta_rad);
}

gx2_real gx2_rotate2d_get_angle(const gx2_rotate2d *r)
{
    if (r == 0) {
        return (gx2_real)0.0;
    }

    return (gx2_real)atan2((double)r->sin_a, (double)r->cos_a);
}

void gx2_rotate2d_invert(gx2_rotate2d *dst, const gx2_rotate2d *src)
{
    if (dst == 0 || src == 0) {
        return;
    }

    dst->cos_a = src->cos_a;
    dst->sin_a = -src->sin_a;
    gx2_rotate2d_normalize_basis(dst);
}

void gx2_rotate2d_compose(gx2_rotate2d *dst,
                          const gx2_rotate2d *a,
                          const gx2_rotate2d *b)
{
    gx2_rotate2d tmp;

    if (dst == 0 || a == 0 || b == 0) {
        return;
    }

    tmp.cos_a = a->cos_a * b->cos_a - a->sin_a * b->sin_a;
    tmp.sin_a = a->sin_a * b->cos_a + a->cos_a * b->sin_a;
    gx2_rotate2d_normalize_basis(&tmp);

    *dst = tmp;
}

/* -------------------------------------------------------------------------
 * Helpers públicos de conversión
 * ------------------------------------------------------------------------- */

gx2_real gx2_rotate2d_deg_to_rad(gx2_real deg)
{
    return gx2d_deg_to_rad(deg);
}

gx2_real gx2_rotate2d_rad_to_deg(gx2_real rad)
{
    return gx2d_rad_to_deg(rad);
}

/* -------------------------------------------------------------------------
 * Aplicación
 * ------------------------------------------------------------------------- */

void gx2_rotate2d_apply_point(const gx2_rotate2d *r,
                              gx2_real x, gx2_real y,
                              gx2_real *out_x, gx2_real *out_y)
{
    gx2_real rx;
    gx2_real ry;

    if (r == 0 || out_x == 0 || out_y == 0) {
        return;
    }

    rx = x * r->cos_a - y * r->sin_a;
    ry = x * r->sin_a + y * r->cos_a;

    *out_x = rx;
    *out_y = ry;
}

void gx2_rotate2d_apply_inverse_point(const gx2_rotate2d *r,
                                      gx2_real x, gx2_real y,
                                      gx2_real *out_x, gx2_real *out_y)
{
    gx2_real rx;
    gx2_real ry;

    if (r == 0 || out_x == 0 || out_y == 0) {
        return;
    }

    rx = x * r->cos_a + y * r->sin_a;
    ry = -x * r->sin_a + y * r->cos_a;

    *out_x = rx;
    *out_y = ry;
}

void gx2_rotate2d_apply_point_pivot(const gx2_rotate2d *r,
                                    gx2_real x, gx2_real y,
                                    gx2_real cx, gx2_real cy,
                                    gx2_real *out_x, gx2_real *out_y)
{
    gx2_real tx;
    gx2_real ty;
    gx2_real rx;
    gx2_real ry;

    if (r == 0 || out_x == 0 || out_y == 0) {
        return;
    }

    tx = x - cx;
    ty = y - cy;

    rx = tx * r->cos_a - ty * r->sin_a;
    ry = tx * r->sin_a + ty * r->cos_a;

    rx += cx;
    ry += cy;

    *out_x = rx;
    *out_y = ry;
}

void gx2_rotate2d_apply_inverse_point_pivot(const gx2_rotate2d *r,
                                            gx2_real x, gx2_real y,
                                            gx2_real cx, gx2_real cy,
                                            gx2_real *out_x, gx2_real *out_y)
{
    gx2_real tx;
    gx2_real ty;
    gx2_real rx;
    gx2_real ry;

    if (r == 0 || out_x == 0 || out_y == 0) {
        return;
    }

    tx = x - cx;
    ty = y - cy;

    rx = tx * r->cos_a + ty * r->sin_a;
    ry = -tx * r->sin_a + ty * r->cos_a;

    rx += cx;
    ry += cy;

    *out_x = rx;
    *out_y = ry;
}

void gx2_rotate2d_apply_vec2(const gx2_rotate2d *r,
                             struct gx2_vec2 *v)
{
    gx2_real x;
    gx2_real y;

    if (r == 0 || v == 0) {
        return;
    }

    x = v->x;
    y = v->y;

    gx2_rotate2d_apply_point(r, x, y, &v->x, &v->y);
}

void gx2_rotate2d_apply_inverse_vec2(const gx2_rotate2d *r,
                                     struct gx2_vec2 *v)
{
    gx2_real x;
    gx2_real y;

    if (r == 0 || v == 0) {
        return;
    }

    x = v->x;
    y = v->y;

    gx2_rotate2d_apply_inverse_point(r, x, y, &v->x, &v->y);
}

void gx2_rotate2d_apply_vec2_pivot(const gx2_rotate2d *r,
                                   struct gx2_vec2 *v,
                                   gx2_real cx, gx2_real cy)
{
    gx2_real x;
    gx2_real y;

    if (r == 0 || v == 0) {
        return;
    }

    x = v->x;
    y = v->y;

    gx2_rotate2d_apply_point_pivot(r, x, y, cx, cy, &v->x, &v->y);
}

void gx2_rotate2d_apply_inverse_vec2_pivot(const gx2_rotate2d *r,
                                           struct gx2_vec2 *v,
                                           gx2_real cx, gx2_real cy)
{
    gx2_real x;
    gx2_real y;

    if (r == 0 || v == 0) {
        return;
    }

    x = v->x;
    y = v->y;

    gx2_rotate2d_apply_inverse_point_pivot(r, x, y, cx, cy, &v->x, &v->y);
}
