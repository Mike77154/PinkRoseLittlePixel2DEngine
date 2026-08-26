/*
 * PinkRose C Engine - gx2_camera2d
 * CC0 1.0 Universal (Public Domain)
 * Autor: Miguel Ángel Quiroz Aveleyra
 */

#include "gx2d_camera.h"

#ifndef GX2_CAMERA2D_MIN_ZOOM
#define GX2_CAMERA2D_MIN_ZOOM ((gx2_real)0.001)
#endif

/* -------------------------------------------------------------------------
 * Helpers internos
 * ------------------------------------------------------------------------- */

static gx2_real gx2_camera2d_clamp_zoom(gx2_real z)
{
    if (z < GX2_CAMERA2D_MIN_ZOOM) {
        z = GX2_CAMERA2D_MIN_ZOOM;
    }
    return z;
}

static void gx2_camera2d_normalize_viewport(gx2_real *x,
                                            gx2_real *y,
                                            gx2_real *w,
                                            gx2_real *h)
{
    if (*w < (gx2_real)0.0) {
        *x += *w;
        *w = -*w;
    }

    if (*h < (gx2_real)0.0) {
        *y += *h;
        *h = -*h;
    }
}

/* -------------------------------------------------------------------------
 * Inicialización
 * ------------------------------------------------------------------------- */

void gx2_camera2d_init(gx2_camera2d *cam)
{
    if (cam == 0) {
        return;
    }

    cam->x = (gx2_real)0.0;
    cam->y = (gx2_real)0.0;

    cam->viewport_x = (gx2_real)0.0;
    cam->viewport_y = (gx2_real)0.0;
    cam->viewport_w = (gx2_real)640.0;
    cam->viewport_h = (gx2_real)480.0;

    cam->origin_x = cam->viewport_w * (gx2_real)0.5;
    cam->origin_y = cam->viewport_h * (gx2_real)0.5;

    cam->zoom = (gx2_real)1.0;
}

/* -------------------------------------------------------------------------
 * Viewport y origen
 * ------------------------------------------------------------------------- */

void gx2_camera2d_set_viewport(gx2_camera2d *cam,
                               gx2_real x, gx2_real y,
                               gx2_real w, gx2_real h)
{
    if (cam == 0) {
        return;
    }

    gx2_camera2d_normalize_viewport(&x, &y, &w, &h);

    cam->viewport_x = x;
    cam->viewport_y = y;
    cam->viewport_w = w;
    cam->viewport_h = h;
}

void gx2_camera2d_set_origin(gx2_camera2d *cam,
                             gx2_real origin_x,
                             gx2_real origin_y)
{
    if (cam == 0) {
        return;
    }

    cam->origin_x = origin_x;
    cam->origin_y = origin_y;
}

void gx2_camera2d_reset_origin_center(gx2_camera2d *cam)
{
    if (cam == 0) {
        return;
    }

    cam->origin_x = cam->viewport_w * (gx2_real)0.5;
    cam->origin_y = cam->viewport_h * (gx2_real)0.5;
}

/* -------------------------------------------------------------------------
 * Posición y movimiento
 * ------------------------------------------------------------------------- */

void gx2_camera2d_set_position(gx2_camera2d *cam,
                               gx2_real x,
                               gx2_real y)
{
    if (cam == 0) {
        return;
    }

    cam->x = x;
    cam->y = y;
}

void gx2_camera2d_move(gx2_camera2d *cam,
                       gx2_real dx,
                       gx2_real dy)
{
    if (cam == 0) {
        return;
    }

    cam->x += dx;
    cam->y += dy;
}

/* -------------------------------------------------------------------------
 * Zoom
 * ------------------------------------------------------------------------- */

void gx2_camera2d_set_zoom(gx2_camera2d *cam,
                           gx2_real zoom)
{
    if (cam == 0) {
        return;
    }

    cam->zoom = gx2_camera2d_clamp_zoom(zoom);
}

void gx2_camera2d_zoom_by(gx2_camera2d *cam,
                          gx2_real factor)
{
    gx2_real z;

    if (cam == 0) {
        return;
    }

    z = cam->zoom * factor;
    cam->zoom = gx2_camera2d_clamp_zoom(z);
}

/* -------------------------------------------------------------------------
 * Conversiones mundo <-> pantalla
 * ------------------------------------------------------------------------- */

void gx2_camera2d_world_to_screen(const gx2_camera2d *cam,
                                  gx2_real wx,
                                  gx2_real wy,
                                  gx2_real *sx,
                                  gx2_real *sy)
{
    gx2_real dx;
    gx2_real dy;
    gx2_real cx;
    gx2_real cy;
    gx2_real zoom;

    if (cam == 0 || sx == 0 || sy == 0) {
        return;
    }

    zoom = gx2_camera2d_clamp_zoom(cam->zoom);

    cx = cam->viewport_x + cam->origin_x;
    cy = cam->viewport_y + cam->origin_y;

    dx = (wx - cam->x) * zoom;
    dy = (wy - cam->y) * zoom;

    *sx = cx + dx;
    *sy = cy + dy;
}

void gx2_camera2d_screen_to_world(const gx2_camera2d *cam,
                                  gx2_real sx,
                                  gx2_real sy,
                                  gx2_real *wx,
                                  gx2_real *wy)
{
    gx2_real cx;
    gx2_real cy;
    gx2_real dx;
    gx2_real dy;
    gx2_real inv_zoom;
    gx2_real zoom;

    if (cam == 0 || wx == 0 || wy == 0) {
        return;
    }

    zoom = gx2_camera2d_clamp_zoom(cam->zoom);

    cx = cam->viewport_x + cam->origin_x;
    cy = cam->viewport_y + cam->origin_y;

    dx = sx - cx;
    dy = sy - cy;

    inv_zoom = (gx2_real)1.0 / zoom;

    dx *= inv_zoom;
    dy *= inv_zoom;

    *wx = cam->x + dx;
    *wy = cam->y + dy;
}
