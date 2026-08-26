/*
 * PinkRose C Engine - gx2d_math
 * CC0 1.0 Universal (Public Domain)
 * Autor: Miguel Ángel Quiroz Aveleyra
 *
 * Utilidades matemáticas básicas para 2D:
 *  - Constantes de pi
 *  - Conversión grados <-> radianes
 *  - Normalización de ángulos
 *  - Clamp, min/max, wrap y lerp genéricos
 *  - Operaciones sobre gx2_vec2 (longitud, normalización, etc.)
 */

#ifndef GX2D_MATH_H
#define GX2D_MATH_H

#ifdef __cplusplus
extern "C" {
#endif

#include "gx2_core.h"

/* -------------------------------------------------------------------------
 * Constantes
 * ------------------------------------------------------------------------- */

#ifndef GX2_PI
#define GX2_PI ((gx2_real)3.14159265358979323846)
#endif

#ifndef GX2_TWO_PI
#define GX2_TWO_PI ((gx2_real)6.28318530717958647692)
#endif

#ifndef GX2_HALF_PI
#define GX2_HALF_PI ((gx2_real)1.57079632679489661923)
#endif

#ifndef GX2D_EPSILON
#define GX2D_EPSILON ((gx2_real)1e-6)
#endif

/* -------------------------------------------------------------------------
 * Funciones escalares
 * ------------------------------------------------------------------------- */

gx2_real gx2d_deg_to_rad(gx2_real deg);
gx2_real gx2d_rad_to_deg(gx2_real rad);

/*
 * Normaliza un ángulo en radianes al rango aproximado [-pi, pi].
 * Útil para mantener ángulos "estables" y evitar overflow de acumulaciones.
 */
gx2_real gx2d_angle_normalize_rad(gx2_real rad);

/* Clamp genérico para gx2_real. */
gx2_real gx2d_clamp(gx2_real v, gx2_real min_v, gx2_real max_v);

/* Mínimo y máximo escalar. */
gx2_real gx2d_min(gx2_real a, gx2_real b);
gx2_real gx2d_max(gx2_real a, gx2_real b);

/*
 * Envuelve value en el rango [min_v, max_v).
 * Si max_v <= min_v, devuelve min_v.
 */
gx2_real gx2d_wrap_range(gx2_real value, gx2_real min_v, gx2_real max_v);

/* Lerp genérico: lerp(a, b, t) = a + (b - a) * t (no clampa t). */
gx2_real gx2d_lerp(gx2_real a, gx2_real b, gx2_real t);

/* Valor absoluto. */
gx2_real gx2d_abs(gx2_real v);

/* Retorna signo de v: -1, 0 o 1 según sea negativo, cero o positivo. */
gx2_real gx2d_sign(gx2_real v);

/* Comparación aproximada de flotantes: |a - b| <= eps (por defecto GX2D_EPSILON). */
int gx2d_almost_equal(gx2_real a, gx2_real b, gx2_real eps);

/* -------------------------------------------------------------------------
 * Operaciones sobre gx2_vec2
 *
 * Aquí definimos la struct canónica usada en todo el engine.
 * ------------------------------------------------------------------------- */

typedef struct gx2_vec2 {
    gx2_real x;
    gx2_real y;
} gx2_vec2;

/* Inicializa el vector a (x, y). */
void gx2d_vec2_set(gx2_vec2 *v, gx2_real x, gx2_real y);

/* Copia src -> dst. */
void gx2d_vec2_copy(gx2_vec2 *dst, const gx2_vec2 *src);

/* Inicializa el vector a (0, 0). */
void gx2d_vec2_zero(gx2_vec2 *v);

/* dst = a + b */
void gx2d_vec2_add(gx2_vec2 *dst,
                   const gx2_vec2 *a,
                   const gx2_vec2 *b);

/* dst = a - b */
void gx2d_vec2_sub(gx2_vec2 *dst,
                   const gx2_vec2 *a,
                   const gx2_vec2 *b);

/* dst = v * s */
void gx2d_vec2_scale(gx2_vec2 *dst,
                     const gx2_vec2 *v,
                     gx2_real s);

/* Producto punto. */
gx2_real gx2d_vec2_dot(const gx2_vec2 *a,
                       const gx2_vec2 *b);

/* Longitud al cuadrado. */
gx2_real gx2d_vec2_length_sq(const gx2_vec2 *v);

/* Longitud. */
gx2_real gx2d_vec2_length(const gx2_vec2 *v);

/* Distancia al cuadrado entre a y b. */
gx2_real gx2d_vec2_distance_sq(const gx2_vec2 *a,
                               const gx2_vec2 *b);

/* Distancia entre a y b. */
gx2_real gx2d_vec2_distance(const gx2_vec2 *a,
                            const gx2_vec2 *b);

/* Normaliza v in-place. Si la longitud es menor que eps, lo deja en (0,0). */
void gx2d_vec2_normalize(gx2_vec2 *v, gx2_real eps);

/* Lerp componente a componente entre a y b. */
void gx2d_vec2_lerp(gx2_vec2 *dst,
                    const gx2_vec2 *a,
                    const gx2_vec2 *b,
                    gx2_real t);

/* Limita la longitud de v a max_len (si es mayor). */
void gx2d_vec2_limit_length(gx2_vec2 *v,
                            gx2_real max_len);

/* Igualdad aproximada de vectores componente a componente. */
int gx2d_vec2_almost_equal(const gx2_vec2 *a,
                           const gx2_vec2 *b,
                           gx2_real eps);

#ifdef __cplusplus
}
#endif

#endif /* GX2D_MATH_H */
