/*
 * PinkRose C Engine - gx2_scale2d
 * CC0 1.0 Universal (Public Domain)
 * Autor: Miguel Ángel Quiroz Aveleyra
 */

#ifndef GX2_SCALE2D_H
#define GX2_SCALE2D_H

#ifdef __cplusplus
extern "C" {
#endif

#include "gx2_core.h"

/*
 * Escala 2D agnóstica:
 *
 *  - sx, sy -> factores de escala en X e Y
 */

typedef struct gx2_scale2d {
    gx2_real sx;
    gx2_real sy;
} gx2_scale2d;

/* Forward-declare del vector 2D real del engine. */
struct gx2_vec2;

/* Inicializa a escala identidad (1, 1). */
void gx2_scale2d_init_identity(gx2_scale2d *s);

/* Inicializa con valores de escala dados. */
void gx2_scale2d_init(gx2_scale2d *s, gx2_real sx, gx2_real sy);

/* Fija nuevos valores de escala. */
void gx2_scale2d_set(gx2_scale2d *s, gx2_real sx, gx2_real sy);

/* Fija escala uniforme (sx = sy = k). */
void gx2_scale2d_set_uniform(gx2_scale2d *s, gx2_real k);

/* Escala uniforme multiplicando ambos ejes por k. */
void gx2_scale2d_scale_by(gx2_scale2d *s, gx2_real k);

/* True si sx ~= sy. */
int gx2_scale2d_is_uniform(const gx2_scale2d *s, gx2_real eps);

/* True si la escala puede invertirse de forma estable. */
int gx2_scale2d_is_invertible(const gx2_scale2d *s);

/* Composición exacta de escalas: dst = a ∘ b. */
void gx2_scale2d_compose(gx2_scale2d *dst,
                         const gx2_scale2d *a,
                         const gx2_scale2d *b);

/* Inversa exacta cuando es posible. Retorna 1 si tuvo éxito. */
int gx2_scale2d_invert(gx2_scale2d *dst, const gx2_scale2d *src);

/* Aplica el escalado a un tamaño (w, h). */
void gx2_scale2d_apply_size(const gx2_scale2d *s,
                            gx2_real w, gx2_real h,
                            gx2_real *out_w, gx2_real *out_h);

/* Aplica el escalado a un punto (x, y). */
void gx2_scale2d_apply_point(const gx2_scale2d *s,
                             gx2_real x, gx2_real y,
                             gx2_real *out_x, gx2_real *out_y);

/* Aplica la escala inversa a un punto. Retorna 1 si tuvo éxito. */
int gx2_scale2d_apply_inverse_point(const gx2_scale2d *s,
                                    gx2_real x, gx2_real y,
                                    gx2_real *out_x, gx2_real *out_y);

/* Aplica el escalado in-place a un gx2_vec2. */
void gx2_scale2d_apply_vec2(const gx2_scale2d *s,
                            struct gx2_vec2 *v);

/* Aplica la escala inversa in-place a un gx2_vec2. Retorna 1 si tuvo éxito. */
int gx2_scale2d_apply_inverse_vec2(const gx2_scale2d *s,
                                   struct gx2_vec2 *v);

#ifdef __cplusplus
}
#endif

#endif /* GX2_SCALE2D_H */
