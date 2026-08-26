/*
 * PinkRose C Engine - gx2_transform2d
 * CC0 1.0 Universal (Public Domain)
 * Autor: Miguel Ángel Quiroz Aveleyra
 */

#include "gx2d_transform.h"
#include "gx2d_affine2d.h"
#include "math_helpers/gx2d_math.h"
#include <math.h>

/* -------------------------------------------------------------------------
 * Helpers internos
 * ------------------------------------------------------------------------- */

static gx2_real gx2_transform2d_deg_to_rad_internal(gx2_real deg)
{
    return gx2d_deg_to_rad(deg);
}

static gx2_real gx2_transform2d_rad_normalize(gx2_real rad)
{
    return gx2d_angle_normalize_rad(rad);
}

static void gx2_transform2d_normalize_basis(gx2_transform2d *t)
{
    gx2_real len_sq;
    gx2_real len;

    if (t == 0) {
        return;
    }

    len_sq = t->cos_a * t->cos_a + t->sin_a * t->sin_a;
    if (len_sq <= (gx2_real)(GX2D_EPSILON * GX2D_EPSILON)) {
        t->cos_a = (gx2_real)1.0;
        t->sin_a = (gx2_real)0.0;
        return;
    }

    len = (gx2_real)sqrt((double)len_sq);
    t->cos_a /= len;
    t->sin_a /= len;
}

static void gx2_transform2d_set_angle_internal(gx2_transform2d *t,
                                               gx2_real radians)
{
    gx2_real norm;

    if (t == 0) {
        return;
    }

    norm = gx2_transform2d_rad_normalize(radians);
    t->cos_a = (gx2_real)cos((double)norm);
    t->sin_a = (gx2_real)sin((double)norm);
}

static void gx2_transform2d_linear_terms(const gx2_transform2d *t,
                                         gx2_real *m00,
                                         gx2_real *m01,
                                         gx2_real *m10,
                                         gx2_real *m11)
{
    *m00 = t->cos_a * t->sx;
    *m01 = -t->sin_a * t->sy;
    *m10 = t->sin_a * t->sx;
    *m11 = t->cos_a * t->sy;
}

/* -------------------------------------------------------------------------
 * Inicialización
 * ------------------------------------------------------------------------- */

void gx2_transform2d_init_identity(gx2_transform2d *t)
{
    if (t == 0) {
        return;
    }

    t->tx = (gx2_real)0.0;
    t->ty = (gx2_real)0.0;
    t->sx = (gx2_real)1.0;
    t->sy = (gx2_real)1.0;

    gx2_transform2d_set_angle_internal(t, (gx2_real)0.0);
}

void gx2_transform2d_init(gx2_transform2d *t,
                          gx2_real tx, gx2_real ty,
                          gx2_real sx, gx2_real sy,
                          gx2_real radians)
{
    if (t == 0) {
        return;
    }

    t->tx = tx;
    t->ty = ty;
    t->sx = sx;
    t->sy = sy;

    gx2_transform2d_set_angle_internal(t, radians);
}

/* -------------------------------------------------------------------------
 * Traslación
 * ------------------------------------------------------------------------- */

void gx2_transform2d_set_position(gx2_transform2d *t,
                                  gx2_real tx, gx2_real ty)
{
    if (t == 0) {
        return;
    }

    t->tx = tx;
    t->ty = ty;
}

void gx2_transform2d_move(gx2_transform2d *t,
                          gx2_real dx, gx2_real dy)
{
    if (t == 0) {
        return;
    }

    t->tx += dx;
    t->ty += dy;
}

/* -------------------------------------------------------------------------
 * Escala
 * ------------------------------------------------------------------------- */

void gx2_transform2d_set_scale(gx2_transform2d *t,
                               gx2_real sx, gx2_real sy)
{
    if (t == 0) {
        return;
    }

    t->sx = sx;
    t->sy = sy;
}

void gx2_transform2d_set_uniform_scale(gx2_transform2d *t,
                                       gx2_real k)
{
    if (t == 0) {
        return;
    }

    t->sx = k;
    t->sy = k;
}

void gx2_transform2d_scale_by(gx2_transform2d *t,
                              gx2_real k)
{
    if (t == 0) {
        return;
    }

    t->sx *= k;
    t->sy *= k;
}

/* -------------------------------------------------------------------------
 * Rotación
 * ------------------------------------------------------------------------- */

void gx2_transform2d_set_basis(gx2_transform2d *t,
                               gx2_real cos_a,
                               gx2_real sin_a)
{
    if (t == 0) {
        return;
    }

    t->cos_a = cos_a;
    t->sin_a = sin_a;
    gx2_transform2d_normalize_basis(t);
}

void gx2_transform2d_set_rotation_rad(gx2_transform2d *t,
                                      gx2_real radians)
{
    gx2_transform2d_set_angle_internal(t, radians);
}

void gx2_transform2d_set_rotation_deg(gx2_transform2d *t,
                                      gx2_real degrees)
{
    gx2_real rad;

    rad = gx2_transform2d_deg_to_rad_internal(degrees);
    gx2_transform2d_set_angle_internal(t, rad);
}

void gx2_transform2d_add_rotation_rad(gx2_transform2d *t,
                                      gx2_real delta_radians)
{
    gx2_real angle;

    if (t == 0) {
        return;
    }

    angle = gx2_transform2d_get_angle(t);
    angle += delta_radians;

    gx2_transform2d_set_angle_internal(t, angle);
}

void gx2_transform2d_add_rotation_deg(gx2_transform2d *t,
                                      gx2_real delta_degrees)
{
    gx2_real delta_rad;

    if (t == 0) {
        return;
    }

    delta_rad = gx2_transform2d_deg_to_rad_internal(delta_degrees);
    gx2_transform2d_add_rotation_rad(t, delta_rad);
}

gx2_real gx2_transform2d_get_angle(const gx2_transform2d *t)
{
    if (t == 0) {
        return (gx2_real)0.0;
    }

    return (gx2_real)atan2((double)t->sin_a, (double)t->cos_a);
}

gx2_real gx2_transform2d_deg_to_rad(gx2_real deg)
{
    return gx2d_deg_to_rad(deg);
}

gx2_real gx2_transform2d_rad_to_deg(gx2_real rad)
{
    return gx2d_rad_to_deg(rad);
}

/* -------------------------------------------------------------------------
 * Propiedades y composición
 * ------------------------------------------------------------------------- */

gx2_real gx2_transform2d_determinant(const gx2_transform2d *t)
{
    gx2_real m00;
    gx2_real m01;
    gx2_real m10;
    gx2_real m11;

    if (t == 0) {
        return (gx2_real)0.0;
    }

    gx2_transform2d_linear_terms(t, &m00, &m01, &m10, &m11);
    return m00 * m11 - m01 * m10;
}

int gx2_transform2d_is_invertible(const gx2_transform2d *t)
{
    gx2_real det;

    if (t == 0) {
        return 0;
    }

    det = gx2_transform2d_determinant(t);
    return gx2d_abs(det) > (gx2_real)GX2D_EPSILON;
}

int gx2_transform2d_compose(gx2_transform2d *dst,
                            const gx2_transform2d *a,
                            const gx2_transform2d *b)
{
    gx2_affine2d af_a;
    gx2_affine2d af_b;
    gx2_affine2d af_out;
    gx2_transform2d tmp;

    if (dst == 0 || a == 0 || b == 0) {
        return 0;
    }

    gx2_affine2d_from_transform(&af_a, a);
    gx2_affine2d_from_transform(&af_b, b);
    gx2_affine2d_compose(&af_out, &af_a, &af_b);

    if (!gx2_affine2d_to_transform(&af_out, &tmp, (gx2_real)GX2D_EPSILON)) {
        return 0;
    }

    *dst = tmp;
    return 1;
}

/* -------------------------------------------------------------------------
 * Exportación matricial
 * ------------------------------------------------------------------------- */

void gx2_transform2d_to_mat2x3(const gx2_transform2d *t,
                               gx2_real out6[6])
{
    gx2_real m00;
    gx2_real m01;
    gx2_real m10;
    gx2_real m11;

    if (t == 0 || out6 == 0) {
        return;
    }

    gx2_transform2d_linear_terms(t, &m00, &m01, &m10, &m11);

    out6[0] = m00;
    out6[1] = m01;
    out6[2] = t->tx;
    out6[3] = m10;
    out6[4] = m11;
    out6[5] = t->ty;
}

void gx2_transform2d_to_mat3(const gx2_transform2d *t,
                             gx2_real out9[9])
{
    gx2_real out6[6];

    if (t == 0 || out9 == 0) {
        return;
    }

    gx2_transform2d_to_mat2x3(t, out6);

    out9[0] = out6[0];
    out9[1] = out6[1];
    out9[2] = out6[2];
    out9[3] = out6[3];
    out9[4] = out6[4];
    out9[5] = out6[5];
    out9[6] = (gx2_real)0.0;
    out9[7] = (gx2_real)0.0;
    out9[8] = (gx2_real)1.0;
}

/* -------------------------------------------------------------------------
 * Aplicación del transform
 * ------------------------------------------------------------------------- */

void gx2_transform2d_apply_point(const gx2_transform2d *t,
                                 gx2_real x, gx2_real y,
                                 gx2_real *out_x, gx2_real *out_y)
{
    gx2_real rx;
    gx2_real ry;

    if (t == 0 || out_x == 0 || out_y == 0) {
        return;
    }

    gx2_transform2d_apply_vector(t, x, y, &rx, &ry);

    rx += t->tx;
    ry += t->ty;

    *out_x = rx;
    *out_y = ry;
}

void gx2_transform2d_apply_vector(const gx2_transform2d *t,
                                  gx2_real x, gx2_real y,
                                  gx2_real *out_x, gx2_real *out_y)
{
    gx2_real sx;
    gx2_real sy;
    gx2_real rx;
    gx2_real ry;

    if (t == 0 || out_x == 0 || out_y == 0) {
        return;
    }

    sx = x * t->sx;
    sy = y * t->sy;

    rx = sx * t->cos_a - sy * t->sin_a;
    ry = sx * t->sin_a + sy * t->cos_a;

    *out_x = rx;
    *out_y = ry;
}

int gx2_transform2d_apply_inverse_point(const gx2_transform2d *t,
                                        gx2_real x, gx2_real y,
                                        gx2_real *out_x, gx2_real *out_y)
{
    gx2_real px;
    gx2_real py;

    if (t == 0 || out_x == 0 || out_y == 0) {
        return 0;
    }

    px = x - t->tx;
    py = y - t->ty;

    return gx2_transform2d_apply_inverse_vector(t, px, py, out_x, out_y);
}

int gx2_transform2d_apply_inverse_vector(const gx2_transform2d *t,
                                         gx2_real x, gx2_real y,
                                         gx2_real *out_x, gx2_real *out_y)
{
    gx2_real m00;
    gx2_real m01;
    gx2_real m10;
    gx2_real m11;
    gx2_real det;
    gx2_real inv_det;

    if (t == 0 || out_x == 0 || out_y == 0) {
        return 0;
    }

    gx2_transform2d_linear_terms(t, &m00, &m01, &m10, &m11);
    det = m00 * m11 - m01 * m10;

    if (gx2d_abs(det) <= (gx2_real)GX2D_EPSILON) {
        return 0;
    }

    inv_det = (gx2_real)1.0 / det;

    *out_x = (m11 * x - m01 * y) * inv_det;
    *out_y = (-m10 * x + m00 * y) * inv_det;
    return 1;
}

void gx2_transform2d_apply_point_pivot(const gx2_transform2d *t,
                                       gx2_real x, gx2_real y,
                                       gx2_real cx, gx2_real cy,
                                       gx2_real *out_x, gx2_real *out_y)
{
    gx2_real lx;
    gx2_real ly;
    gx2_real rx;
    gx2_real ry;

    if (t == 0 || out_x == 0 || out_y == 0) {
        return;
    }

    lx = x - cx;
    ly = y - cy;

    gx2_transform2d_apply_vector(t, lx, ly, &rx, &ry);

    rx += cx + t->tx;
    ry += cy + t->ty;

    *out_x = rx;
    *out_y = ry;
}


int gx2_transform2d_apply_inverse_point_pivot(const gx2_transform2d *t,
                                              gx2_real x, gx2_real y,
                                              gx2_real cx, gx2_real cy,
                                              gx2_real *out_x, gx2_real *out_y)
{
    gx2_real lx;
    gx2_real ly;
    gx2_real rx;
    gx2_real ry;
    int ok;

    if (t == 0 || out_x == 0 || out_y == 0) {
        return 0;
    }

    lx = x - (cx + t->tx);
    ly = y - (cy + t->ty);

    ok = gx2_transform2d_apply_inverse_vector(t, lx, ly, &rx, &ry);
    if (!ok) {
        return 0;
    }

    *out_x = rx + cx;
    *out_y = ry + cy;
    return 1;
}

void gx2_transform2d_apply_vec2(const gx2_transform2d *t,
                                struct gx2_vec2 *v)
{
    gx2_real x;
    gx2_real y;

    if (t == 0 || v == 0) {
        return;
    }

    x = v->x;
    y = v->y;

    gx2_transform2d_apply_point(t, x, y, &v->x, &v->y);
}

int gx2_transform2d_apply_inverse_vec2(const gx2_transform2d *t,
                                       struct gx2_vec2 *v)
{
    gx2_real x;
    gx2_real y;

    if (t == 0 || v == 0) {
        return 0;
    }

    x = v->x;
    y = v->y;

    return gx2_transform2d_apply_inverse_point(t, x, y, &v->x, &v->y);
}


int gx2_transform2d_apply_inverse_vec2_pivot(const gx2_transform2d *t,
                                             struct gx2_vec2 *v,
                                             gx2_real cx, gx2_real cy)
{
    gx2_real x;
    gx2_real y;

    if (t == 0 || v == 0) {
        return 0;
    }

    x = v->x;
    y = v->y;

    return gx2_transform2d_apply_inverse_point_pivot(t, x, y, cx, cy, &v->x, &v->y);
}

void gx2_transform2d_apply_vec2_pivot(const gx2_transform2d *t,
                                      struct gx2_vec2 *v,
                                      gx2_real cx, gx2_real cy)
{
    gx2_real x;
    gx2_real y;

    if (t == 0 || v == 0) {
        return;
    }

    x = v->x;
    y = v->y;

    gx2_transform2d_apply_point_pivot(t, x, y, cx, cy, &v->x, &v->y);
}
