/*
 * PinkRose C Engine - gx2_move2d
 * CC0 1.0 Universal (Public Domain)
 * Autor: Miguel Ángel Quiroz Aveleyra
 *
 * Implementación mínima de movimiento 2D (posición + velocidad).
 */

#include "gx2d_move2d.h"

/* -------------------------------------------------------------------------
 * Helpers internos
 * ------------------------------------------------------------------------- */

static void gx2_body_normalize_rect(gx2_real *x,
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
 * API pública
 * ------------------------------------------------------------------------- */

void gx2_body_init(gx2_body *b, gx2_real x, gx2_real y)
{
    if (b == 0) {
        return;
    }

    gx2d_vec2_set(&b->pos, x, y);
    gx2d_vec2_zero(&b->vel);
}

void gx2_body_set_pos(gx2_body *b, gx2_real x, gx2_real y)
{
    if (b == 0) {
        return;
    }

    b->pos.x = x;
    b->pos.y = y;
}

void gx2_body_set_vel(gx2_body *b, gx2_real vx, gx2_real vy)
{
    if (b == 0) {
        return;
    }

    b->vel.x = vx;
    b->vel.y = vy;
}

void gx2_body_move(gx2_body *b, gx2_real dx, gx2_real dy)
{
    if (b == 0) {
        return;
    }

    b->pos.x += dx;
    b->pos.y += dy;
}

void gx2_body_add_vel(gx2_body *b, gx2_real dvx, gx2_real dvy)
{
    if (b == 0) {
        return;
    }

    b->vel.x += dvx;
    b->vel.y += dvy;
}

void gx2_body_update(gx2_body *b, gx2_real dt)
{
    if (b == 0) {
        return;
    }

    b->pos.x += b->vel.x * dt;
    b->pos.y += b->vel.y * dt;
}

void gx2_body_stop(gx2_body *b)
{
    if (b == 0) {
        return;
    }

    b->vel.x = (gx2_real)0.0;
    b->vel.y = (gx2_real)0.0;
}

void gx2_body_clamp_rect(gx2_body *b,
                         gx2_real x, gx2_real y,
                         gx2_real w, gx2_real h)
{
    gx2_real max_x;
    gx2_real max_y;

    if (b == 0) {
        return;
    }

    gx2_body_normalize_rect(&x, &y, &w, &h);

    max_x = x + w;
    max_y = y + h;

    if (b->pos.x < x) {
        b->pos.x = x;
    } else if (b->pos.x > max_x) {
        b->pos.x = max_x;
    }

    if (b->pos.y < y) {
        b->pos.y = y;
    } else if (b->pos.y > max_y) {
        b->pos.y = max_y;
    }
}

void gx2_body_wrap_rect(gx2_body *b,
                        gx2_real x, gx2_real y,
                        gx2_real w, gx2_real h)
{
    gx2_real max_x;
    gx2_real max_y;

    if (b == 0) {
        return;
    }

    gx2_body_normalize_rect(&x, &y, &w, &h);

    max_x = x + w;
    max_y = y + h;

    if (w <= (gx2_real)0.0) {
        b->pos.x = x;
    } else if (b->pos.x < x || b->pos.x > max_x) {
        b->pos.x = gx2d_wrap_range(b->pos.x, x, max_x);
    }

    if (h <= (gx2_real)0.0) {
        b->pos.y = y;
    } else if (b->pos.y < y || b->pos.y > max_y) {
        b->pos.y = gx2d_wrap_range(b->pos.y, y, max_y);
    }
}
