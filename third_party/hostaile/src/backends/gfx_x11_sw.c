/* gfx_x11_sw.c - X11 software presenter backend (XPutImage) */

#if !defined(_WIN32) && !defined(__APPLE__) && !defined(HOSTAILE_DISABLE_X11)

#include <X11/Xlib.h>
#include <stdlib.h>
#include <string.h>

#include "hostaile/hostaile_backend.h"

typedef struct X11_SWState {
    Display* dpy;
    int screen;
    Window win;

    GC gc;

    XImage* img;
    int width;
    int height;
    int stride_bytes;
} X11_SWState;

static void x11_sw_destroy_image(X11_SWState* st)
{
    if (!st) return;

    if (st->img) {
        /* XDestroyImage also frees img->data when using the default destroy proc. */
        XDestroyImage(st->img);
        st->img = 0;
    }

    st->width = 0;
    st->height = 0;
    st->stride_bytes = 0;
}

static Host_Result x11_sw_create_image(X11_SWState* st, int w, int h)
{
    Visual* vis;
    int depth;
    char* data;
    int stride;

    if (!st) return HOSTA_ERROR_ARGUMENT;
    if (w <= 0 || h <= 0) return HOSTA_ERROR_ARGUMENT;

    x11_sw_destroy_image(st);

    vis = DefaultVisual(st->dpy, st->screen);
    depth = DefaultDepth(st->dpy, st->screen);

    stride = w * 4;
    data = (char*)malloc((size_t)stride * (size_t)h);
    if (!data) return HOSTA_ERROR_OUT_OF_MEM;

    memset(data, 0, (size_t)stride * (size_t)h);

    st->img = XCreateImage(
        st->dpy,
        vis,
        (unsigned int)depth,
        ZPixmap,
        0,
        data,
        (unsigned int)w,
        (unsigned int)h,
        32,
        stride
    );

    if (!st->img) {
        free(data);
        return HOSTA_ERROR_BACKEND;
    }

    st->width = w;
    st->height = h;
    st->stride_bytes = stride;

    return HOSTA_OK;
}

static Host_Result x11_sw_create(Host_Window* owner_window, const Host_GfxDesc* desc, void** out_gfx_state)
{
    X11_SWState* st;
    Host_NativeHandle h_disp;
    Host_NativeHandle h_win;
    Host_Result r;
    int cw, ch;

    (void)desc;

    if (!owner_window || !out_gfx_state) return HOSTA_ERROR_ARGUMENT;

    r = host_window_query(owner_window, HOSTA_IID_X11_DISPLAY, &h_disp);
    if (r != HOSTA_OK || !h_disp.ptr) return HOSTA_ERROR_BACKEND;

    r = host_window_query(owner_window, HOSTA_IID_X11_WINDOW, &h_win);
    if (r != HOSTA_OK || h_win.uptr == 0) return HOSTA_ERROR_BACKEND;

    st = (X11_SWState*)malloc(sizeof(X11_SWState));
    if (!st) return HOSTA_ERROR_OUT_OF_MEM;
    memset(st, 0, sizeof(X11_SWState));

    st->dpy = (Display*)h_disp.ptr;
    st->screen = DefaultScreen(st->dpy);
    st->win = (Window)h_win.uptr;

    st->gc = XCreateGC(st->dpy, st->win, 0, 0);
    if (!st->gc) {
        free(st);
        return HOSTA_ERROR_BACKEND;
    }

    host_window_get_client_size(owner_window, &cw, &ch);
    if (cw <= 0) cw = 1;
    if (ch <= 0) ch = 1;

    r = x11_sw_create_image(st, cw, ch);
    if (r != HOSTA_OK) {
        if (st->gc) XFreeGC(st->dpy, st->gc);
        free(st);
        return r;
    }

    *out_gfx_state = st;
    return HOSTA_OK;
}

static void x11_sw_destroy(void* gfx_state)
{
    X11_SWState* st = (X11_SWState*)gfx_state;
    if (!st) return;

    x11_sw_destroy_image(st);

    if (st->gc) {
        XFreeGC(st->dpy, st->gc);
        st->gc = 0;
    }

    free(st);
}

static Host_Result x11_sw_resize(void* gfx_state, int w, int h)
{
    X11_SWState* st = (X11_SWState*)gfx_state;
    if (!st) return HOSTA_ERROR_ARGUMENT;
    return x11_sw_create_image(st, w, h);
}

static Host_Result x11_sw_make_current(void* gfx_state)
{
    (void)gfx_state;
    return HOSTA_OK;
}

static Host_Result x11_sw_present(void* gfx_state)
{
    X11_SWState* st = (X11_SWState*)gfx_state;
    if (!st || !st->img) return HOSTA_ERROR_NOT_READY;

    XPutImage(st->dpy, st->win, st->gc, st->img, 0, 0, 0, 0,
              (unsigned int)st->width, (unsigned int)st->height);

    XFlush(st->dpy);
    return HOSTA_OK;
}

static Host_Result x11_sw_lock_pixels(void* gfx_state, Host_PixelBuffer* out)
{
    X11_SWState* st = (X11_SWState*)gfx_state;
    if (!st || !out) return HOSTA_ERROR_ARGUMENT;
    if (!st->img || !st->img->data) return HOSTA_ERROR_NOT_READY;

    out->pixels = (void*)st->img->data;
    out->width = st->width;
    out->height = st->height;
    out->stride_bytes = st->stride_bytes;
    out->format_fourcc = HOSTA_PIXFMT_BGRA32; /* best-effort */
    return HOSTA_OK;
}

static void x11_sw_unlock_pixels(void* gfx_state)
{
    (void)gfx_state;
}

static Host_Result x11_sw_query(void* gfx_state, HostA_U32 iid, Host_NativeHandle* out)
{
    X11_SWState* st = (X11_SWState*)gfx_state;
    if (!st || !out) return HOSTA_ERROR_ARGUMENT;
    out->ptr = 0;
    out->uptr = 0;

    if (iid == HOSTA_IID_X11_DISPLAY || iid == HOSTA_IID_NATIVE_DISPLAY) {
        out->ptr = (void*)st->dpy;
        out->uptr = (HostA_UPTR)st->dpy;
        return HOSTA_OK;
    }

    if (iid == HOSTA_IID_X11_WINDOW || iid == HOSTA_IID_NATIVE_WINDOW) {
        out->uptr = (HostA_UPTR)st->win;
        return HOSTA_OK;
    }

    return HOSTA_ERROR_UNSUPPORTED;
}

static const Host_GfxVTable g_x11_sw_vt = {
    "x11_sw",
    x11_sw_create,
    x11_sw_destroy,
    x11_sw_resize,
    x11_sw_make_current,
    x11_sw_present,
    x11_sw_lock_pixels,
    x11_sw_unlock_pixels,
    x11_sw_query
};

void hostaile_register_gfx_x11_sw(void)
{
    host_register_gfx_backend(&g_x11_sw_vt);
}

#else
#include "hostaile/hostaile_backend.h"
void hostaile_register_gfx_x11_sw(void) { }
#endif
