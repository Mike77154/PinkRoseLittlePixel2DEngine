/*
 * PinkRose C Engine - gx2_camera2d
 * CC0 1.0 Universal (Public Domain)
 * Autor: Miguel Ángel Quiroz Aveleyra
 *
 * Cámara 2D simple para motores tipo retro:
 *  - Posición en mundo (x, y)
 *  - Viewport en pantalla (x, y, w, h)
 *  - Origen (origin_x, origin_y) donde se dibuja el centro de la cámara
 *  - Zoom (factor de escala)
 */

#ifndef GX2_CAMERA2D_H
#define GX2_CAMERA2D_H

#ifdef __cplusplus
extern "C" {
#endif

#include "gx2_core.h"

typedef struct gx2_camera2d {
    /* Centro de la cámara en coordenadas de mundo. */
    gx2_real x;
    gx2_real y;

    /* Viewport en pantalla donde se dibuja la escena. */
    gx2_real viewport_x;
    gx2_real viewport_y;
    gx2_real viewport_w;
    gx2_real viewport_h;

    /*
     * Origen dentro del viewport que corresponde al centro de la cámara.
     * Por defecto es el centro del viewport: (viewport_w/2, viewport_h/2).
     */
    gx2_real origin_x;
    gx2_real origin_y;

    /* Factor de zoom (1.0 = tamaño normal). */
    gx2_real zoom;
} gx2_camera2d;

/* Inicializa la cámara con valores por defecto. */
void gx2_camera2d_init(gx2_camera2d *cam);

/*
 * Fija el viewport en pantalla.
 * Si w o h son negativos, el viewport se normaliza automáticamente.
 */
void gx2_camera2d_set_viewport(gx2_camera2d *cam,
                               gx2_real x, gx2_real y,
                               gx2_real w, gx2_real h);

/* Fuerza el origen (en coords de pantalla) donde se dibuja el centro. */
void gx2_camera2d_set_origin(gx2_camera2d *cam,
                             gx2_real origin_x,
                             gx2_real origin_y);

/* Resetea el origen al centro del viewport actual. */
void gx2_camera2d_reset_origin_center(gx2_camera2d *cam);

/* Posición absoluta de la cámara en mundo. */
void gx2_camera2d_set_position(gx2_camera2d *cam,
                               gx2_real x,
                               gx2_real y);

/* Desplaza la cámara en mundo. */
void gx2_camera2d_move(gx2_camera2d *cam,
                       gx2_real dx,
                       gx2_real dy);

/* Fija un factor de zoom absoluto. */
void gx2_camera2d_set_zoom(gx2_camera2d *cam,
                           gx2_real zoom);

/* Multiplica el zoom actual por factor. */
void gx2_camera2d_zoom_by(gx2_camera2d *cam,
                          gx2_real factor);

/*
 * Convierte un punto de mundo (wx, wy) a pantalla (sx, sy),
 * usando el viewport, origen y zoom actuales.
 */
void gx2_camera2d_world_to_screen(const gx2_camera2d *cam,
                                  gx2_real wx,
                                  gx2_real wy,
                                  gx2_real *sx,
                                  gx2_real *sy);

/*
 * Convierte un punto de pantalla (sx, sy) a coordenadas de mundo (wx, wy),
 * inverso de world_to_screen.
 */
void gx2_camera2d_screen_to_world(const gx2_camera2d *cam,
                                  gx2_real sx,
                                  gx2_real sy,
                                  gx2_real *wx,
                                  gx2_real *wy);

#ifdef __cplusplus
}
#endif

#endif /* GX2_CAMERA2D_H */
