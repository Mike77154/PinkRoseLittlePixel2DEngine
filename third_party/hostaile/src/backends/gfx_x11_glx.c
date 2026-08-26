/* gfx_x11_glx.c - X11 GLX OpenGL context backend (best-effort) */

#if !defined(_WIN32) && !defined(__APPLE__) && !defined(HOSTAILE_DISABLE_X11) && !defined(HOSTAILE_DISABLE_GLX)

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <GL/gl.h>
#include <GL/glx.h>
#include <stdlib.h>
#include <string.h>

#include "hostaile/hostaile_backend.h"

typedef int (*PFNGLXSWAPINTERVALEXTPROC)(Display*, GLXDrawable, int);

typedef struct X11_GLXState {
    Display* dpy;
    Window win;
    GLXContext ctx;

    int vsync;
    PFNGLXSWAPINTERVALEXTPROC glXSwapIntervalEXT;
} X11_GLXState;

static Host_Result x11_glx_create(Host_Window* owner_window, const Host_GfxDesc* desc, void** out_gfx_state)
{
    X11_GLXState* st;
    Host_NativeHandle h_disp;
    Host_NativeHandle h_win;
    Host_Result r;
    XWindowAttributes attr;
    XVisualInfo templ;
    XVisualInfo* vi;
    int nvi;

    if (!owner_window || !out_gfx_state) return HOSTA_ERROR_ARGUMENT;

    r = host_window_query(owner_window, HOSTA_IID_X11_DISPLAY, &h_disp);
    if (r != HOSTA_OK || !h_disp.ptr) return HOSTA_ERROR_BACKEND;

    r = host_window_query(owner_window, HOSTA_IID_X11_WINDOW, &h_win);
    if (r != HOSTA_OK || h_win.uptr == 0) return HOSTA_ERROR_BACKEND;

    st = (X11_GLXState*)malloc(sizeof(X11_GLXState));
    if (!st) return HOSTA_ERROR_OUT_OF_MEM;
    memset(st, 0, sizeof(X11_GLXState));

    st->dpy = (Display*)h_disp.ptr;
    st->win = (Window)h_win.uptr;
    st->vsync = desc ? desc->vsync : 0;

    /* Get the window visual and try to create a GLX context compatible with it. */
    if (!XGetWindowAttributes(st->dpy, st->win, &attr)) {
        free(st);
        return HOSTA_ERROR_BACKEND;
    }

    memset(&templ, 0, sizeof(templ));
    templ.visualid = XVisualIDFromVisual(attr.visual);

    vi = XGetVisualInfo(st->dpy, VisualIDMask, &templ, &nvi);
    if (!vi || nvi <= 0) {
        if (vi) XFree(vi);
        free(st);
        return HOSTA_ERROR_BACKEND;
    }

    st->ctx = glXCreateContext(st->dpy, vi, 0, True);
    XFree(vi);

    if (!st->ctx) {
        free(st);
        return HOSTA_ERROR_BACKEND;
    }

    if (!glXMakeCurrent(st->dpy, st->win, st->ctx)) {
        glXDestroyContext(st->dpy, st->ctx);
        free(st);
        return HOSTA_ERROR_BACKEND;
    }

    /* Best-effort vsync */
    st->glXSwapIntervalEXT = (PFNGLXSWAPINTERVALEXTPROC)glXGetProcAddressARB((const GLubyte*)"glXSwapIntervalEXT");
    if (st->glXSwapIntervalEXT) {
        st->glXSwapIntervalEXT(st->dpy, st->win, st->vsync ? 1 : 0);
    }

    *out_gfx_state = st;
    return HOSTA_OK;
}

static void x11_glx_destroy(void* gfx_state)
{
    X11_GLXState* st = (X11_GLXState*)gfx_state;
    if (!st) return;

    if (st->ctx) {
        glXMakeCurrent(st->dpy, None, NULL);
        glXDestroyContext(st->dpy, st->ctx);
        st->ctx = 0;
    }

    free(st);
}

static Host_Result x11_glx_resize(void* gfx_state, int w, int h)
{
    (void)gfx_state;
    (void)w;
    (void)h;
    return HOSTA_OK;
}

static Host_Result x11_glx_make_current(void* gfx_state)
{
    X11_GLXState* st = (X11_GLXState*)gfx_state;
    if (!st) return HOSTA_ERROR_ARGUMENT;
    if (!st->ctx) return HOSTA_ERROR_NOT_READY;
    if (!glXMakeCurrent(st->dpy, st->win, st->ctx)) return HOSTA_ERROR_BACKEND;
    return HOSTA_OK;
}

static Host_Result x11_glx_present(void* gfx_state)
{
    X11_GLXState* st = (X11_GLXState*)gfx_state;
    if (!st) return HOSTA_ERROR_ARGUMENT;
    if (!st->ctx) return HOSTA_ERROR_NOT_READY;
    glXSwapBuffers(st->dpy, st->win);
    return HOSTA_OK;
}

static Host_Result x11_glx_lock_pixels(void* gfx_state, Host_PixelBuffer* out)
{
    (void)gfx_state;
    (void)out;
    return HOSTA_ERROR_UNSUPPORTED;
}

static void x11_glx_unlock_pixels(void* gfx_state)
{
    (void)gfx_state;
}

static Host_Result x11_glx_query(void* gfx_state, HostA_U32 iid, Host_NativeHandle* out)
{
    X11_GLXState* st = (X11_GLXState*)gfx_state;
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

static const Host_GfxVTable g_x11_glx_vt = {
    "x11_glx",
    x11_glx_create,
    x11_glx_destroy,
    x11_glx_resize,
    x11_glx_make_current,
    x11_glx_present,
    x11_glx_lock_pixels,
    x11_glx_unlock_pixels,
    x11_glx_query
};

void hostaile_register_gfx_x11_glx(void)
{
    host_register_gfx_backend(&g_x11_glx_vt);
}

#else
#include "hostaile/hostaile_backend.h"
void hostaile_register_gfx_x11_glx(void) { }
#endif
