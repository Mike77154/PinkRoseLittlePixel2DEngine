/* gx2_move2d.h - Librería mínima para movimiento 2D (posición + velocidad) */
/* Diseñada para C89 y motores 2D retro / PinkRose Engine */

#ifndef GX2_MOVE2D_H
#define GX2_MOVE2D_H

#ifdef __cplusplus
extern "C" {
#endif

#include "gx2_core.h"
#include "math_helpers/gx2d_math.h"

/* Cuerpo con posición y velocidad en un plano 2D */
typedef struct gx2_body {
    gx2_vec2 pos;
    gx2_vec2 vel;
} gx2_body;

/* Inicializa el cuerpo en (x, y) con velocidad cero. */
void gx2_body_init(gx2_body *b, gx2_real x, gx2_real y);

/* Setters básicos */
void gx2_body_set_pos(gx2_body *b, gx2_real x, gx2_real y);
void gx2_body_set_vel(gx2_body *b, gx2_real vx, gx2_real vy);

/* Desplazar posición directamente */
void gx2_body_move(gx2_body *b, gx2_real dx, gx2_real dy);

/* Sumar velocidad (aceleración simple) */
void gx2_body_add_vel(gx2_body *b, gx2_real dvx, gx2_real dvy);

/*
 * Actualizar posición según velocidad y delta de tiempo (dt en segundos).
 * dt puede ser negativo si se desea "rebobinar" el movimiento de forma explícita.
 */
void gx2_body_update(gx2_body *b, gx2_real dt);

/* Detener el cuerpo (velocidad = 0) */
void gx2_body_stop(gx2_body *b);

/*
 * Limitar la posición a un rectángulo (x, y, w, h).
 * Si w o h son negativos, el rectángulo se normaliza automáticamente.
 */
void gx2_body_clamp_rect(
    gx2_body *b,
    gx2_real x, gx2_real y,
    gx2_real w, gx2_real h
);

/*
 * Hacer wrap dentro de un rectángulo (pantalla toroidal).
 * Si se produce overshoot grande en un solo frame, también se corrige.
 * Si w o h son negativos, el rectángulo se normaliza automáticamente.
 */
void gx2_body_wrap_rect(
    gx2_body *b,
    gx2_real x, gx2_real y,
    gx2_real w, gx2_real h
);

#ifdef __cplusplus
}
#endif

#endif /* GX2_MOVE2D_H */
