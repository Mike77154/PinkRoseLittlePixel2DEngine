/* rend_backend_gfx_softfb.c - Backend software framebuffer (BGRA32)
 *
 * ✅ 100% agnóstico: no Win32, no GL, no DX.
 * ✅ Perfecto para conectarlo con "presentators" o cualquier blit.
 *
 * C89 compatible.
 */

#include "rendimental_internal.h"

#include <string.h> /* memset */

typedef struct Ren_GfxDevice_SoftFB {
    Ren_GfxDevice base;
    Ren_Window *win; /* para detectar resize */

    unsigned char *pixels; /* BGRA */
    int width;
    int height;
    int stride_bytes;

    Ren_SoftFB_View view; /* expuesto via query_interface */
} Ren_GfxDevice_SoftFB;

static void softfb_update_view(Ren_GfxDevice_SoftFB *d)
{
    d->view.pixels_bgra  = (void*)d->pixels;
    d->view.width        = d->width;
    d->view.height       = d->height;
    d->view.stride_bytes = d->stride_bytes;
}

static void softfb_argb_to_bgra(unsigned long argb, unsigned char out_bgra[4])
{
    unsigned char a = (unsigned char)((argb >> 24) & 0xFF);
    unsigned char r = (unsigned char)((argb >> 16) & 0xFF);
    unsigned char g = (unsigned char)((argb >> 8)  & 0xFF);
    unsigned char b = (unsigned char)( argb        & 0xFF);

    out_bgra[0] = b;
    out_bgra[1] = g;
    out_bgra[2] = r;
    out_bgra[3] = a;
}

static void softfb_get_win_size(Ren_Window *win, int *out_w, int *out_h)
{
    int w = 0, h = 0;
    if (win && win->vt && win->vt->get_client_size) {
        win->vt->get_client_size(win, &w, &h);
    }
    if (w <= 0) w = 640;
    if (h <= 0) h = 480;
    *out_w = w;
    *out_h = h;
}

static Ren_Result softfb_alloc_pixels(Ren_GfxDevice_SoftFB *d, int w, int h)
{
    size_t size;
    unsigned char *p;

    if (!d || w <= 0 || h <= 0) return REN_ERROR_INVALID_ARGUMENT;

    size = (size_t)w * (size_t)h * 4u;
    p = (unsigned char*)ren__malloc(size);
    if (!p) return REN_ERROR_OUT_OF_MEMORY;

    /* Limpiar a negro */
    memset(p, 0, size);

    if (d->pixels) {
        ren__free(d->pixels);
    }

    d->pixels = p;
    d->width  = w;
    d->height = h;
    d->stride_bytes = w * 4;
    softfb_update_view(d);

    return REN_OK;
}

/* ------------------------------------------------------------------------- */
/* vtable impl                                                               */
/* ------------------------------------------------------------------------- */

static Ren_GfxDevice *softfb_create(Ren_Window *win, const Ren_GfxDesc *desc)
{
    Ren_GfxDevice_SoftFB *d;
    int w, h;

    (void)desc;

    d = (Ren_GfxDevice_SoftFB*)ren__malloc(sizeof(Ren_GfxDevice_SoftFB));
    if (!d) return 0;

    d->base.vt = 0; /* set por el fill */
    d->base.impl = 0;
    d->win = win;
    d->pixels = 0;
    d->width = d->height = 0;
    d->stride_bytes = 0;
    d->view.pixels_bgra = 0;
    d->view.width = d->view.height = d->view.stride_bytes = 0;

    softfb_get_win_size(win, &w, &h);
    if (softfb_alloc_pixels(d, w, h) != REN_OK) {
        ren__free(d);
        return 0;
    }

    return (Ren_GfxDevice*)d;
}

static void softfb_destroy(Ren_GfxDevice *dev)
{
    Ren_GfxDevice_SoftFB *d = (Ren_GfxDevice_SoftFB*)dev;
    if (!d) return;

    if (d->pixels) {
        ren__free(d->pixels);
    }
    ren__free(d);
}

static void softfb_resize(Ren_GfxDevice *dev, int w, int h)
{
    Ren_GfxDevice_SoftFB *d = (Ren_GfxDevice_SoftFB*)dev;
    if (!d) return;
    if (w <= 0 || h <= 0) return;
    (void)softfb_alloc_pixels(d, w, h);
}

static void softfb_begin_frame(Ren_GfxDevice *dev)
{
    Ren_GfxDevice_SoftFB *d = (Ren_GfxDevice_SoftFB*)dev;
    int w, h;

    if (!d) return;

    softfb_get_win_size(d->win, &w, &h);
    if (w != d->width || h != d->height) {
        (void)softfb_alloc_pixels(d, w, h);
    }
}

static void softfb_clear(Ren_GfxDevice *dev, unsigned long argb)
{
    Ren_GfxDevice_SoftFB *d = (Ren_GfxDevice_SoftFB*)dev;
    unsigned char c[4];
    int x, y;

    if (!d || !d->pixels) return;

    softfb_argb_to_bgra(argb, c);

    /* Llenado simple; C89 friendly. */
    for (y = 0; y < d->height; ++y) {
        unsigned char *row = d->pixels + (size_t)y * (size_t)d->stride_bytes;
        for (x = 0; x < d->width; ++x) {
            unsigned char *px = row + (size_t)x * 4u;
            px[0] = c[0];
            px[1] = c[1];
            px[2] = c[2];
            px[3] = c[3];
        }
    }
}

static void softfb_end_frame(Ren_GfxDevice *dev)
{
    (void)dev;
    /* nada: este backend es offscreen; el usuario presenta externamente */
}

static void softfb_draw_rect(Ren_GfxDevice *dev,
                             int x, int y, int w, int h,
                             unsigned long argb)
{
    Ren_GfxDevice_SoftFB *d = (Ren_GfxDevice_SoftFB*)dev;
    unsigned char c[4];
    int x0, y0, x1, y1;
    int i, j;

    if (!d || !d->pixels) return;
    if (w <= 0 || h <= 0) return;

    /* clip */
    x0 = x;
    y0 = y;
    x1 = x + w;
    y1 = y + h;

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > d->width)  x1 = d->width;
    if (y1 > d->height) y1 = d->height;

    if (x0 >= x1 || y0 >= y1) return;

    softfb_argb_to_bgra(argb, c);

    for (j = y0; j < y1; ++j) {
        unsigned char *row = d->pixels + (size_t)j * (size_t)d->stride_bytes;
        for (i = x0; i < x1; ++i) {
            unsigned char *px = row + (size_t)i * 4u;
            px[0] = c[0];
            px[1] = c[1];
            px[2] = c[2];
            px[3] = c[3];
        }
    }
}

static void *softfb_query_interface(Ren_GfxDevice *dev, const char *iid)
{
    Ren_GfxDevice_SoftFB *d = (Ren_GfxDevice_SoftFB*)dev;
    if (!d || !iid) return 0;

    if (strcmp(iid, REN_IID_SOFTFB_VIEW) == 0) {
        return (void*)&d->view;
    }

    return 0;
}

/* ------------------------------------------------------------------------- */
/* Export fill                                                               */
/* ------------------------------------------------------------------------- */

void rendimental_softfb_fill_vtable(Ren_GfxVTable *out_vt)
{
    if (!out_vt) return;
    out_vt->create          = softfb_create;
    out_vt->destroy         = softfb_destroy;
    out_vt->resize          = softfb_resize;
    out_vt->begin_frame     = softfb_begin_frame;
    out_vt->clear           = softfb_clear;
    out_vt->end_frame       = softfb_end_frame;
    out_vt->draw_rect       = softfb_draw_rect;
    out_vt->query_interface = softfb_query_interface;
}
