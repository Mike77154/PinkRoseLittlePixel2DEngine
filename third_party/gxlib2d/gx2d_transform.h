/*
 * PinkRose C Engine - gx2_transform2d
 * CC0 1.0 Universal (Public Domain)
 * Autor: Miguel Ángel Quiroz Aveleyra
 */

#ifndef GX2_TRANSFORM2D_H
#define GX2_TRANSFORM2D_H

#ifdef __cplusplus
extern "C" {
#endif

#include "gx2_core.h"

/*
 * Transformación 2D tipo TRS:
 *
 *  - tx, ty  -> traslación
 *  - sx, sy  -> escala
 *  - cos_a, sin_a -> rotación precalculada
 *
 * El orden que se aplica es:
 *   1) Escala
 *   2) Rotación
 *   3) Traslación
 *
 * Nota importante:
 * Esta representación es excelente para TRS directo, pero NO es cerrada
 * para toda composición afín 2D arbitraria (puede aparecer shear).
 * Para cierre algebraico total usa gx2_affine2d.
 */

typedef struct gx2_transform2d {
    gx2_real tx;
    gx2_real ty;
    gx2_real sx;
    gx2_real sy;
    gx2_real cos_a;
    gx2_real sin_a;
} gx2_transform2d;

/* Forward-declare para integrarse con tu vec2 real. */
struct gx2_vec2;

/* Inicializa a identidad (sin traslación, escala 1 y sin rotación). */
void gx2_transform2d_init_identity(gx2_transform2d *t);

/*
 * Inicializa con parámetros completos:
 *  - posición (tx, ty)
 *  - escala   (sx, sy)
 *  - rotación en radianes
 */
void gx2_transform2d_init(gx2_transform2d *t,
                          gx2_real tx, gx2_real ty,
                          gx2_real sx, gx2_real sy,
                          gx2_real radians);

/* --- Traslación --- */

void gx2_transform2d_set_position(gx2_transform2d *t,
                                  gx2_real tx, gx2_real ty);

void gx2_transform2d_move(gx2_transform2d *t,
                          gx2_real dx, gx2_real dy);

/* --- Escala --- */

void gx2_transform2d_set_scale(gx2_transform2d *t,
                               gx2_real sx, gx2_real sy);

void gx2_transform2d_set_uniform_scale(gx2_transform2d *t,
                                       gx2_real k);

void gx2_transform2d_scale_by(gx2_transform2d *t,
                              gx2_real k);

/* --- Rotación --- */

void gx2_transform2d_set_basis(gx2_transform2d *t,
                               gx2_real cos_a,
                               gx2_real sin_a);

void gx2_transform2d_set_rotation_rad(gx2_transform2d *t,
                                      gx2_real radians);

void gx2_transform2d_set_rotation_deg(gx2_transform2d *t,
                                      gx2_real degrees);

void gx2_transform2d_add_rotation_rad(gx2_transform2d *t,
                                      gx2_real delta_radians);

void gx2_transform2d_add_rotation_deg(gx2_transform2d *t,
                                      gx2_real delta_degrees);

gx2_real gx2_transform2d_get_angle(const gx2_transform2d *t);

/* Helpers de conversión (delegan al core math). */
gx2_real gx2_transform2d_deg_to_rad(gx2_real deg);
gx2_real gx2_transform2d_rad_to_deg(gx2_real rad);

/* -------------------------------------------------------------------------
 * Propiedades y composición
 * ------------------------------------------------------------------------- */

/* Determinante de la parte lineal del transform. */
gx2_real gx2_transform2d_determinant(const gx2_transform2d *t);

/* True si la parte lineal es invertible de forma estable. */
int gx2_transform2d_is_invertible(const gx2_transform2d *t);

/*
 * Composición exacta dentro de la familia TRS:
 * dst = a ∘ b (primero b, luego a).
 *
 * Retorna 1 si la composición pudo expresarse exactamente como TRS.
 * Retorna 0 si la composición introduce shear; en ese caso dst no se modifica.
 *
 * Para composición afín cerrada usa gx2_affine2d_compose().
 */
int gx2_transform2d_compose(gx2_transform2d *dst,
                            const gx2_transform2d *a,
                            const gx2_transform2d *b);

/* -------------------------------------------------------------------------
 * Exportación matricial
 * ------------------------------------------------------------------------- */

/*
 * Exporta en formato 2x3 row-major:
 * [ m00 m01 tx ]
 * [ m10 m11 ty ]
 *
 * out6 = { m00, m01, tx, m10, m11, ty }
 */
void gx2_transform2d_to_mat2x3(const gx2_transform2d *t,
                               gx2_real out6[6]);

/*
 * Exporta en formato 3x3 row-major:
 * [ m00 m01 tx ]
 * [ m10 m11 ty ]
 * [ 0   0   1  ]
 */
void gx2_transform2d_to_mat3(const gx2_transform2d *t,
                             gx2_real out9[9]);

/* -------------------------------------------------------------------------
 * Aplicación del transform
 * ------------------------------------------------------------------------- */

void gx2_transform2d_apply_point(const gx2_transform2d *t,
                                 gx2_real x, gx2_real y,
                                 gx2_real *out_x, gx2_real *out_y);

/* Aplica sólo la parte lineal (sin traslación). */
void gx2_transform2d_apply_vector(const gx2_transform2d *t,
                                  gx2_real x, gx2_real y,
                                  gx2_real *out_x, gx2_real *out_y);

/*
 * Aplica la inversa del transform a un punto.
 * Retorna 1 si tuvo éxito; 0 si el transform no es invertible.
 */
int gx2_transform2d_apply_inverse_point(const gx2_transform2d *t,
                                        gx2_real x, gx2_real y,
                                        gx2_real *out_x, gx2_real *out_y);

/*
 * Aplica la inversa de la parte lineal a un vector.
 * Retorna 1 si tuvo éxito; 0 si el transform no es invertible.
 */
int gx2_transform2d_apply_inverse_vector(const gx2_transform2d *t,
                                         gx2_real x, gx2_real y,
                                         gx2_real *out_x, gx2_real *out_y);

/*
 * Aplica el transform a un punto con pivote (cx, cy).
 * El pivote se considera en espacio local del punto.
 */
void gx2_transform2d_apply_point_pivot(const gx2_transform2d *t,
                                       gx2_real x, gx2_real y,
                                       gx2_real cx, gx2_real cy,
                                       gx2_real *out_x, gx2_real *out_y);


/*
 * Aplica la inversa del transform a un punto con pivote.
 * Retorna 1 si tuvo éxito; 0 si el transform no es invertible.
 */
int gx2_transform2d_apply_inverse_point_pivot(const gx2_transform2d *t,
                                              gx2_real x, gx2_real y,
                                              gx2_real cx, gx2_real cy,
                                              gx2_real *out_x, gx2_real *out_y);

/* Aplica el transform a un gx2_vec2 (in-place). */
void gx2_transform2d_apply_vec2(const gx2_transform2d *t,
                                struct gx2_vec2 *v);

/* Aplica la inversa del transform a un gx2_vec2 (in-place). */
int gx2_transform2d_apply_inverse_vec2(const gx2_transform2d *t,
                                       struct gx2_vec2 *v);


/* Aplica la inversa del transform a un gx2_vec2 con pivote (in-place). */
int gx2_transform2d_apply_inverse_vec2_pivot(const gx2_transform2d *t,
                                             struct gx2_vec2 *v,
                                             gx2_real cx, gx2_real cy);

/* Aplica el transform a un gx2_vec2 con pivote (in-place). */
void gx2_transform2d_apply_vec2_pivot(const gx2_transform2d *t,
                                      struct gx2_vec2 *v,
                                      gx2_real cx, gx2_real cy);

#ifdef __cplusplus
}
#endif

#endif /* GX2_TRANSFORM2D_H */
