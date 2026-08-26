/*
 * PinkRose C Engine - gx2_rotate2d
 * CC0 1.0 Universal (Public Domain)
 * Autor: Miguel Ángel Quiroz Aveleyra
 */

#ifndef GX2_ROTATE2D_H
#define GX2_ROTATE2D_H

#ifdef __cplusplus
extern "C" {
#endif

#include "gx2_core.h"

/*
 * Rotación 2D agnóstica:
 *
 *  - cos_a, sin_a -> rotación precalculada
 *
 * El ángulo se almacena implícitamente a través de (cos_a, sin_a).
 */

typedef struct gx2_rotate2d {
    gx2_real cos_a;
    gx2_real sin_a;
} gx2_rotate2d;

/* Forward-declare del vector 2D real del engine. */
struct gx2_vec2;

/* Inicializa a rotación identidad (0 rad). */
void gx2_rotate2d_init_identity(gx2_rotate2d *r);

/* Inicializa con un ángulo en radianes. */
void gx2_rotate2d_init_rad(gx2_rotate2d *r, gx2_real radians);

/* Inicializa con un ángulo en grados. */
void gx2_rotate2d_init_deg(gx2_rotate2d *r, gx2_real degrees);

/*
 * Fija la base de rotación directamente y la normaliza.
 * Si (cos_a, sin_a) es degenerado, se fuerza a identidad.
 */
void gx2_rotate2d_set_basis(gx2_rotate2d *r,
                            gx2_real cos_a,
                            gx2_real sin_a);

/* Fija la rotación absoluta en radianes. */
void gx2_rotate2d_set_rotation_rad(gx2_rotate2d *r, gx2_real radians);

/* Fija la rotación absoluta en grados. */
void gx2_rotate2d_set_rotation_deg(gx2_rotate2d *r, gx2_real degrees);

/* Suma una rotación (delta) en radianes. */
void gx2_rotate2d_add_rotation_rad(gx2_rotate2d *r, gx2_real delta_radians);

/* Suma una rotación (delta) en grados. */
void gx2_rotate2d_add_rotation_deg(gx2_rotate2d *r, gx2_real delta_degrees);

/* Obtiene el ángulo actual en radianes. */
gx2_real gx2_rotate2d_get_angle(const gx2_rotate2d *r);

/* Inversa exacta de una rotación. */
void gx2_rotate2d_invert(gx2_rotate2d *dst, const gx2_rotate2d *src);

/* Composición exacta: dst = a ∘ b (primero b, luego a). */
void gx2_rotate2d_compose(gx2_rotate2d *dst,
                          const gx2_rotate2d *a,
                          const gx2_rotate2d *b);

/* Helpers de conversión delegando al core de math 2D. */
gx2_real gx2_rotate2d_deg_to_rad(gx2_real deg);
gx2_real gx2_rotate2d_rad_to_deg(gx2_real rad);

/* Aplica la rotación a un punto (x, y) alrededor del origen. */
void gx2_rotate2d_apply_point(const gx2_rotate2d *r,
                              gx2_real x, gx2_real y,
                              gx2_real *out_x, gx2_real *out_y);

/* Aplica la inversa de la rotación a un punto (x, y) alrededor del origen. */
void gx2_rotate2d_apply_inverse_point(const gx2_rotate2d *r,
                                      gx2_real x, gx2_real y,
                                      gx2_real *out_x, gx2_real *out_y);

/*
 * Aplica la rotación a un punto (x, y) alrededor de un pivote (cx, cy).
 * El pivote se considera en coordenadas del mismo espacio.
 */
void gx2_rotate2d_apply_point_pivot(const gx2_rotate2d *r,
                                    gx2_real x, gx2_real y,
                                    gx2_real cx, gx2_real cy,
                                    gx2_real *out_x, gx2_real *out_y);

/* Aplica la inversa alrededor de un pivote. */
void gx2_rotate2d_apply_inverse_point_pivot(const gx2_rotate2d *r,
                                            gx2_real x, gx2_real y,
                                            gx2_real cx, gx2_real cy,
                                            gx2_real *out_x, gx2_real *out_y);

/* Aplica la rotación in-place a un gx2_vec2 alrededor del origen. */
void gx2_rotate2d_apply_vec2(const gx2_rotate2d *r,
                             struct gx2_vec2 *v);

/* Aplica la inversa in-place a un gx2_vec2 alrededor del origen. */
void gx2_rotate2d_apply_inverse_vec2(const gx2_rotate2d *r,
                                     struct gx2_vec2 *v);

/* Aplica la rotación in-place a un gx2_vec2 alrededor de un pivote. */
void gx2_rotate2d_apply_vec2_pivot(const gx2_rotate2d *r,
                                   struct gx2_vec2 *v,
                                   gx2_real cx, gx2_real cy);

/* Aplica la inversa in-place a un gx2_vec2 alrededor de un pivote. */
void gx2_rotate2d_apply_inverse_vec2_pivot(const gx2_rotate2d *r,
                                           struct gx2_vec2 *v,
                                           gx2_real cx, gx2_real cy);

#ifdef __cplusplus
}
#endif

#endif /* GX2_ROTATE2D_H */
