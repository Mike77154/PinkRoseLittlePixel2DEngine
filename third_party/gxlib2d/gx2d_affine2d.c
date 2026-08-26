/*
 * PinkRose C Engine - gx2_affine2d
 * CC0 1.0 Universal (Public Domain)
 * Autor: Miguel Ángel Quiroz Aveleyra
 */

#include "gx2d_affine2d.h"
#include "math_helpers/gx2d_math.h"
#include <math.h>

/* -------------------------------------------------------------------------
 * Helpers internos
 * ------------------------------------------------------------------------- */

static void gx2_affine2d_extract_trs(const gx2_affine2d *a,
                                     gx2_transform2d *t,
                                     gx2_real eps,
                                     int *ok)
{
    gx2_real len0_sq;
    gx2_real len1_sq;
    gx2_real len0;
    gx2_real len1;
    gx2_real dot;
    gx2_real cos_a;
    gx2_real sin_a;
    gx2_real sx;
    gx2_real sy;
    gx2_real expected_x;
    gx2_real expected_y;
    gx2_real basis_x;
    gx2_real basis_y;

    *ok = 0;

    if (a == 0 || t == 0) {
        return;
    }

    if (eps <= (gx2_real)0.0) {
        eps = (gx2_real)GX2D_EPSILON;
    }

    len0_sq = a->m00 * a->m00 + a->m10 * a->m10;
    len1_sq = a->m01 * a->m01 + a->m11 * a->m11;

    len0 = (len0_sq > (gx2_real)0.0) ? (gx2_real)sqrt((double)len0_sq) : (gx2_real)0.0;
    len1 = (len1_sq > (gx2_real)0.0) ? (gx2_real)sqrt((double)len1_sq) : (gx2_real)0.0;

    if (len0 <= eps && len1 <= eps) {
        gx2_transform2d_init_identity(t);
        t->sx = (gx2_real)0.0;
        t->sy = (gx2_real)0.0;
        t->tx = a->tx;
        t->ty = a->ty;
        *ok = 1;
        return;
    }

    dot = a->m00 * a->m01 + a->m10 * a->m11;
    if (gx2d_abs(dot) > eps * gx2d_max((gx2_real)1.0, len0 * len1)) {
        return;
    }

    if (len0 > eps) {
        cos_a = a->m00 / len0;
        sin_a = a->m10 / len0;
        sx = len0;

        basis_x = -sin_a;
        basis_y = cos_a;
        sy = a->m01 * basis_x + a->m11 * basis_y;

        expected_x = basis_x * sy;
        expected_y = basis_y * sy;

        if (!gx2d_almost_equal(a->m01, expected_x, eps)
            || !gx2d_almost_equal(a->m11, expected_y, eps)) {
            return;
        }
    } else {
        cos_a = a->m11 / len1;
        sin_a = -a->m01 / len1;
        sy = len1;

        basis_x = cos_a;
        basis_y = sin_a;
        sx = a->m00 * basis_x + a->m10 * basis_y;

        expected_x = basis_x * sx;
        expected_y = basis_y * sx;

        if (!gx2d_almost_equal(a->m00, expected_x, eps)
            || !gx2d_almost_equal(a->m10, expected_y, eps)) {
            return;
        }
    }

    t->tx = a->tx;
    t->ty = a->ty;
    t->sx = sx;
    t->sy = sy;
    gx2_transform2d_set_basis(t, cos_a, sin_a);
    *ok = 1;
}

/* -------------------------------------------------------------------------
 * Inicialización
 * ------------------------------------------------------------------------- */

void gx2_affine2d_init_identity(gx2_affine2d *a)
{
    if (a == 0) {
        return;
    }

    a->m00 = (gx2_real)1.0;
    a->m01 = (gx2_real)0.0;
    a->m10 = (gx2_real)0.0;
    a->m11 = (gx2_real)1.0;
    a->tx = (gx2_real)0.0;
    a->ty = (gx2_real)0.0;
}

void gx2_affine2d_init(gx2_affine2d *a,
                       gx2_real m00, gx2_real m01,
                       gx2_real m10, gx2_real m11,
                       gx2_real tx, gx2_real ty)
{
    if (a == 0) {
        return;
    }

    a->m00 = m00;
    a->m01 = m01;
    a->m10 = m10;
    a->m11 = m11;
    a->tx = tx;
    a->ty = ty;
}

void gx2_affine2d_from_transform(gx2_affine2d *a,
                                 const gx2_transform2d *t)
{
    if (a == 0 || t == 0) {
        return;
    }

    a->m00 = t->cos_a * t->sx;
    a->m01 = -t->sin_a * t->sy;
    a->m10 = t->sin_a * t->sx;
    a->m11 = t->cos_a * t->sy;
    a->tx = t->tx;
    a->ty = t->ty;
}

int gx2_affine2d_to_transform(const gx2_affine2d *a,
                              gx2_transform2d *t,
                              gx2_real eps)
{
    int ok;

    gx2_affine2d_extract_trs(a, t, eps, &ok);
    return ok;
}

/* -------------------------------------------------------------------------
 * Propiedades
 * ------------------------------------------------------------------------- */

gx2_real gx2_affine2d_determinant(const gx2_affine2d *a)
{
    if (a == 0) {
        return (gx2_real)0.0;
    }

    return a->m00 * a->m11 - a->m01 * a->m10;
}

int gx2_affine2d_is_invertible(const gx2_affine2d *a)
{
    gx2_real det;

    if (a == 0) {
        return 0;
    }

    det = gx2_affine2d_determinant(a);
    return gx2d_abs(det) > (gx2_real)GX2D_EPSILON;
}

/* -------------------------------------------------------------------------
 * Composición e inversión
 * ------------------------------------------------------------------------- */

void gx2_affine2d_compose(gx2_affine2d *dst,
                          const gx2_affine2d *a,
                          const gx2_affine2d *b)
{
    gx2_affine2d tmp;

    if (dst == 0 || a == 0 || b == 0) {
        return;
    }

    tmp.m00 = a->m00 * b->m00 + a->m01 * b->m10;
    tmp.m01 = a->m00 * b->m01 + a->m01 * b->m11;
    tmp.m10 = a->m10 * b->m00 + a->m11 * b->m10;
    tmp.m11 = a->m10 * b->m01 + a->m11 * b->m11;

    tmp.tx = a->m00 * b->tx + a->m01 * b->ty + a->tx;
    tmp.ty = a->m10 * b->tx + a->m11 * b->ty + a->ty;

    *dst = tmp;
}

int gx2_affine2d_invert(gx2_affine2d *dst, const gx2_affine2d *src)
{
    gx2_real det;
    gx2_real inv_det;
    gx2_affine2d tmp;

    if (dst == 0 || src == 0) {
        return 0;
    }

    det = gx2_affine2d_determinant(src);
    if (gx2d_abs(det) <= (gx2_real)GX2D_EPSILON) {
        return 0;
    }

    inv_det = (gx2_real)1.0 / det;

    tmp.m00 = src->m11 * inv_det;
    tmp.m01 = -src->m01 * inv_det;
    tmp.m10 = -src->m10 * inv_det;
    tmp.m11 = src->m00 * inv_det;

    tmp.tx = -(tmp.m00 * src->tx + tmp.m01 * src->ty);
    tmp.ty = -(tmp.m10 * src->tx + tmp.m11 * src->ty);

    *dst = tmp;
    return 1;
}

/* -------------------------------------------------------------------------
 * Exportación matricial
 * ------------------------------------------------------------------------- */

void gx2_affine2d_to_mat2x3(const gx2_affine2d *a, gx2_real out6[6])
{
    if (a == 0 || out6 == 0) {
        return;
    }

    out6[0] = a->m00;
    out6[1] = a->m01;
    out6[2] = a->tx;
    out6[3] = a->m10;
    out6[4] = a->m11;
    out6[5] = a->ty;
}

void gx2_affine2d_to_mat3(const gx2_affine2d *a, gx2_real out9[9])
{
    if (a == 0 || out9 == 0) {
        return;
    }

    out9[0] = a->m00;
    out9[1] = a->m01;
    out9[2] = a->tx;
    out9[3] = a->m10;
    out9[4] = a->m11;
    out9[5] = a->ty;
    out9[6] = (gx2_real)0.0;
    out9[7] = (gx2_real)0.0;
    out9[8] = (gx2_real)1.0;
}

/* -------------------------------------------------------------------------
 * Aplicación
 * ------------------------------------------------------------------------- */

void gx2_affine2d_apply_point(const gx2_affine2d *a,
                              gx2_real x, gx2_real y,
                              gx2_real *out_x, gx2_real *out_y)
{
    if (a == 0 || out_x == 0 || out_y == 0) {
        return;
    }

    *out_x = a->m00 * x + a->m01 * y + a->tx;
    *out_y = a->m10 * x + a->m11 * y + a->ty;
}

void gx2_affine2d_apply_vector(const gx2_affine2d *a,
                               gx2_real x, gx2_real y,
                               gx2_real *out_x, gx2_real *out_y)
{
    if (a == 0 || out_x == 0 || out_y == 0) {
        return;
    }

    *out_x = a->m00 * x + a->m01 * y;
    *out_y = a->m10 * x + a->m11 * y;
}

int gx2_affine2d_apply_inverse_point(const gx2_affine2d *a,
                                     gx2_real x, gx2_real y,
                                     gx2_real *out_x, gx2_real *out_y)
{
    gx2_real det;
    gx2_real inv_det;
    gx2_real px;
    gx2_real py;

    if (a == 0 || out_x == 0 || out_y == 0) {
        return 0;
    }

    det = gx2_affine2d_determinant(a);
    if (gx2d_abs(det) <= (gx2_real)GX2D_EPSILON) {
        return 0;
    }

    inv_det = (gx2_real)1.0 / det;
    px = x - a->tx;
    py = y - a->ty;

    *out_x = (a->m11 * px - a->m01 * py) * inv_det;
    *out_y = (-a->m10 * px + a->m00 * py) * inv_det;
    return 1;
}

int gx2_affine2d_apply_inverse_vector(const gx2_affine2d *a,
                                      gx2_real x, gx2_real y,
                                      gx2_real *out_x, gx2_real *out_y)
{
    gx2_real det;
    gx2_real inv_det;

    if (a == 0 || out_x == 0 || out_y == 0) {
        return 0;
    }

    det = gx2_affine2d_determinant(a);
    if (gx2d_abs(det) <= (gx2_real)GX2D_EPSILON) {
        return 0;
    }

    inv_det = (gx2_real)1.0 / det;

    *out_x = (a->m11 * x - a->m01 * y) * inv_det;
    *out_y = (-a->m10 * x + a->m00 * y) * inv_det;
    return 1;
}

void gx2_affine2d_apply_vec2(const gx2_affine2d *a,
                             struct gx2_vec2 *v)
{
    gx2_real x;
    gx2_real y;

    if (a == 0 || v == 0) {
        return;
    }

    x = v->x;
    y = v->y;
    gx2_affine2d_apply_point(a, x, y, &v->x, &v->y);
}

int gx2_affine2d_apply_inverse_vec2(const gx2_affine2d *a,
                                    struct gx2_vec2 *v)
{
    gx2_real x;
    gx2_real y;

    if (a == 0 || v == 0) {
        return 0;
    }

    x = v->x;
    y = v->y;
    return gx2_affine2d_apply_inverse_point(a, x, y, &v->x, &v->y);
}
