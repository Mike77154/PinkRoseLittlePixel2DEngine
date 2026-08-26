/*
 * PinkRose C Engine - gx2_affine2d
 * CC0 1.0 Universal (Public Domain)
 * Autor: Miguel Ángel Quiroz Aveleyra
 *
 * Transformación afín 2D cerrada:
 *
 *   x' = m00*x + m01*y + tx
 *   y' = m10*x + m11*y + ty
 *
 * Este módulo sí es cerrado bajo composición e inversión (si det != 0).
 */

#ifndef GX2_AFFINE2D_H
#define GX2_AFFINE2D_H

#ifdef __cplusplus
extern "C" {
#endif

#include "gx2d_transform.h"

typedef struct gx2_affine2d {
    gx2_real m00;
    gx2_real m01;
    gx2_real m10;
    gx2_real m11;
    gx2_real tx;
    gx2_real ty;
} gx2_affine2d;

struct gx2_vec2;

/* Inicialización */
void gx2_affine2d_init_identity(gx2_affine2d *a);

void gx2_affine2d_init(gx2_affine2d *a,
                       gx2_real m00, gx2_real m01,
                       gx2_real m10, gx2_real m11,
                       gx2_real tx, gx2_real ty);

/* Conversión exacta desde TRS. */
void gx2_affine2d_from_transform(gx2_affine2d *a,
                                 const gx2_transform2d *t);

/*
 * Conversión de afín -> TRS.
 * Retorna 1 si la matriz puede expresarse exactamente como TRS sin shear.
 * Retorna 0 en caso contrario.
 */
int gx2_affine2d_to_transform(const gx2_affine2d *a,
                              gx2_transform2d *t,
                              gx2_real eps);

/* Propiedades */
gx2_real gx2_affine2d_determinant(const gx2_affine2d *a);
int gx2_affine2d_is_invertible(const gx2_affine2d *a);

/* Composición exacta: dst = a ∘ b (primero b, luego a). */
void gx2_affine2d_compose(gx2_affine2d *dst,
                          const gx2_affine2d *a,
                          const gx2_affine2d *b);

/* Inversa exacta cuando es posible. Retorna 1 si tuvo éxito. */
int gx2_affine2d_invert(gx2_affine2d *dst, const gx2_affine2d *src);

/* Exportación matricial */
void gx2_affine2d_to_mat2x3(const gx2_affine2d *a, gx2_real out6[6]);
void gx2_affine2d_to_mat3(const gx2_affine2d *a, gx2_real out9[9]);

/* Aplicación */
void gx2_affine2d_apply_point(const gx2_affine2d *a,
                              gx2_real x, gx2_real y,
                              gx2_real *out_x, gx2_real *out_y);

void gx2_affine2d_apply_vector(const gx2_affine2d *a,
                               gx2_real x, gx2_real y,
                               gx2_real *out_x, gx2_real *out_y);

int gx2_affine2d_apply_inverse_point(const gx2_affine2d *a,
                                     gx2_real x, gx2_real y,
                                     gx2_real *out_x, gx2_real *out_y);

int gx2_affine2d_apply_inverse_vector(const gx2_affine2d *a,
                                      gx2_real x, gx2_real y,
                                      gx2_real *out_x, gx2_real *out_y);

void gx2_affine2d_apply_vec2(const gx2_affine2d *a,
                             struct gx2_vec2 *v);

int gx2_affine2d_apply_inverse_vec2(const gx2_affine2d *a,
                                    struct gx2_vec2 *v);

#ifdef __cplusplus
}
#endif

#endif /* GX2_AFFINE2D_H */
