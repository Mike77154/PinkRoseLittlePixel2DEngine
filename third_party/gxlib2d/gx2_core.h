/* gx2_core.h - Tipos básicos para PinkRose / GX2 engine */
/* Diseñado para ser C89 y fácil de portar a fixed-point u otras plataformas */

#ifndef GX2_CORE_H
#define GX2_CORE_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Tipo numérico principal del motor.
 * Puede redefinirse antes de incluir este header para usar fixed-point
 * u otro tipo escalar compatible.
 */
#ifndef GX2_REAL_TYPE
#define GX2_REAL_TYPE float
#endif

typedef GX2_REAL_TYPE gx2_real;

/* Tipo para tiempos en milisegundos, con origen definido por el usuario. */
typedef unsigned long gx2_time_ms;

#ifdef __cplusplus
}
#endif

#endif /* GX2_CORE_H */
