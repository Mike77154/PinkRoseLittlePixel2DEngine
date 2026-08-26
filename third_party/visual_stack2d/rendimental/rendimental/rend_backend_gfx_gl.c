/* rend_backend_gfx_gl.c - Backend OpenGL genérico para Rendimental
 *
 * ✅ Agnóstico de ventana: el contexto y swap se proveen por RenGL_WindowFuncs.
 * ✅ Soporta "per-window" vía win->vt->query_interface(REN_IID_GL_WINDOWFUNCS).
 * ✅ Mantiene compatibilidad con la API anterior (fallback global).
 *
 * C89 compatible.
 */

#include "rend_backend_gfx_gl.h"
#include "rendimental_backend.h"

#ifndef RENDIMENTAL_ENABLE_OPENGL
#define RENDIMENTAL_ENABLE_OPENGL 1
#endif

#if RENDIMENTAL_ENABLE_OPENGL

/* Incluimos OpenGL "clásico". En Win32 se linkea con opengl32 */
#include <GL/gl.h>

/* fallback global (compat con tu versión original) */
static RenGL_WindowFuncs g_fallback_gl_win_funcs;

/* ------------------------------------------------------------------------- */
/* Estructura interna del dispositivo Gfx para GL                            */
/* ------------------------------------------------------------------------- */

typedef struct Ren_GfxDevice_GL {
    Ren_GfxDevice base;
    RenGL_WindowFuncs win;
    int width;
    int height;
} Ren_GfxDevice_GL;

/* ------------------------------------------------------------------------- */
/* Interfaz pública de configuración (fallback)                              */
/* ------------------------------------------------------------------------- */

void rendimental_gl_set_window_funcs(const RenGL_WindowFuncs *funcs)
{
    if (!funcs) {
        g_fallback_gl_win_funcs.user            = 0;
        g_fallback_gl_win_funcs.get_client_size = 0;
        g_fallback_gl_win_funcs.make_current    = 0;
        g_fallback_gl_win_funcs.swap_buffers    = 0;
        return;
    }

    g_fallback_gl_win_funcs = *funcs;
}

/* ------------------------------------------------------------------------- */
/* Helpers internos                                                          */
/* ------------------------------------------------------------------------- */

static void gl_color_argb_to_float(unsigned long argb,
                                  float *r, float *g, float *b, float *a)
{
    unsigned char A = (unsigned char)((argb >> 24) & 0xFF);
    unsigned char R = (unsigned char)((argb >> 16) & 0xFF);
    unsigned char G = (unsigned char)((argb >> 8)  & 0xFF);
    unsigned char B = (unsigned char)( argb        & 0xFF);

    *r = (float)R / 255.0f;
    *g = (float)G / 255.0f;
    *b = (float)B / 255.0f;
    *a = (float)A / 255.0f;
}

static void gl_setup_ortho_2d(int width, int height)
{
    glViewport(0, 0, width, height);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    /* Ortho invertida para que (0,0) esté arriba-izq */
    glOrtho(0.0, (double)width, (double)height, 0.0, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static int gl_get_window_funcs(Ren_Window *win, RenGL_WindowFuncs *out_funcs)
{
    void *p;

    if (!out_funcs) return 0;
    out_funcs->user = 0;
    out_funcs->get_client_size = 0;
    out_funcs->make_current = 0;
    out_funcs->swap_buffers = 0;

    if (win && win->vt && win->vt->query_interface) {
        p = win->vt->query_interface(win, REN_IID_GL_WINDOWFUNCS);
        if (p) {
            *out_funcs = *(const RenGL_WindowFuncs*)p;
            return (out_funcs->make_current && out_funcs->get_client_size) ? 1 : 0;
        }
    }

    /* fallback compat */
    if (g_fallback_gl_win_funcs.make_current && g_fallback_gl_win_funcs.get_client_size) {
        *out_funcs = g_fallback_gl_win_funcs;
        return 1;
    }

    return 0;
}

/* ------------------------------------------------------------------------- */
/* Implementación Ren_GfxVTable para GL                                      */
/* ------------------------------------------------------------------------- */

static Ren_GfxDevice *gl_create(Ren_Window *win, const Ren_GfxDesc *desc)
{
    Ren_GfxDevice_GL *dev;
    RenGL_WindowFuncs wf;
    int w = 0;
    int h = 0;

    (void)desc;

    if (!gl_get_window_funcs(win, &wf)) {
        return 0;
    }

    dev = (Ren_GfxDevice_GL*)ren__malloc(sizeof(Ren_GfxDevice_GL));
    if (!dev) {
        return 0;
    }

    dev->base.vt = 0; /* lo setea el core */
    dev->base.impl = 0;
    dev->win = wf;
    dev->width  = 0;
    dev->height = 0;

    dev->win.get_client_size(dev->win.user, &w, &h);
    if (w <= 0) w = 640;
    if (h <= 0) h = 480;
    dev->width  = w;
    dev->height = h;

    if (dev->win.make_current(dev->win.user) != 0) {
        ren__free(dev);
        return 0;
    }

    gl_setup_ortho_2d(dev->width, dev->height);

    return (Ren_GfxDevice*)dev;
}

static void gl_destroy(Ren_GfxDevice *device)
{
    Ren_GfxDevice_GL *dev = (Ren_GfxDevice_GL*)device;
    if (!dev) return;
    ren__free(dev);
}

static void gl_resize(Ren_GfxDevice *device, int w, int h)
{
    Ren_GfxDevice_GL *dev = (Ren_GfxDevice_GL*)device;
    if (!dev) return;

    dev->width  = w;
    dev->height = h;

    if (dev->win.make_current) {
        if (dev->win.make_current(dev->win.user) == 0) {
            gl_setup_ortho_2d(dev->width, dev->height);
        }
    }
}

static void gl_begin_frame(Ren_GfxDevice *device)
{
    Ren_GfxDevice_GL *dev = (Ren_GfxDevice_GL*)device;
    if (!dev) return;

    if (dev->win.make_current) {
        if (dev->win.make_current(dev->win.user) != 0) {
            return;
        }
    }
}

static void gl_clear(Ren_GfxDevice *device, unsigned long argb)
{
    Ren_GfxDevice_GL *dev = (Ren_GfxDevice_GL*)device;
    float r, g, b, a;

    if (!dev) return;

    gl_color_argb_to_float(argb, &r, &g, &b, &a);
    glClearColor(r, g, b, a);
    glClear(GL_COLOR_BUFFER_BIT);
}

static void gl_end_frame(Ren_GfxDevice *device)
{
    Ren_GfxDevice_GL *dev = (Ren_GfxDevice_GL*)device;
    if (!dev) return;

    if (dev->win.swap_buffers) {
        dev->win.swap_buffers(dev->win.user);
    }
}

static void gl_draw_rect(Ren_GfxDevice *device,
                         int x, int y, int w, int h,
                         unsigned long argb)
{
    Ren_GfxDevice_GL *dev = (Ren_GfxDevice_GL*)device;
    float r, g, b, a;

    if (!dev) return;

    gl_color_argb_to_float(argb, &r, &g, &b, &a);

    glColor4f(r, g, b, a);

    glBegin(GL_QUADS);
        glVertex2i(x,     y);
        glVertex2i(x + w, y);
        glVertex2i(x + w, y + h);
        glVertex2i(x,     y + h);
    glEnd();
}

void rendimental_gl_fill_vtable(Ren_GfxVTable *out_vt)
{
    if (!out_vt) return;

    out_vt->create          = gl_create;
    out_vt->destroy         = gl_destroy;
    out_vt->resize          = gl_resize;
    out_vt->begin_frame     = gl_begin_frame;
    out_vt->clear           = gl_clear;
    out_vt->end_frame       = gl_end_frame;
    out_vt->draw_rect       = gl_draw_rect;
    out_vt->query_interface = 0;
}

#else /* RENDIMENTAL_ENABLE_OPENGL == 0 */

#include <string.h>

static RenGL_WindowFuncs g_fallback_gl_win_funcs;

void rendimental_gl_set_window_funcs(const RenGL_WindowFuncs *funcs)
{
    if (!funcs) {
        g_fallback_gl_win_funcs.user            = 0;
        g_fallback_gl_win_funcs.get_client_size = 0;
        g_fallback_gl_win_funcs.make_current    = 0;
        g_fallback_gl_win_funcs.swap_buffers    = 0;
        return;
    }

    g_fallback_gl_win_funcs = *funcs;
}

void rendimental_gl_fill_vtable(Ren_GfxVTable *out_vt)
{
    if (!out_vt) return;
    memset(out_vt, 0, sizeof(*out_vt));
}

#endif
