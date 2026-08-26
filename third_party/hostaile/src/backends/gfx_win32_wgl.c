/* gfx_win32_wgl.c - Win32 WGL OpenGL context backend */

#if defined(_WIN32)

#include <windows.h>
#include <GL/gl.h>
#include <stdlib.h>
#include <string.h>

#include "hostaile/hostaile_backend.h"

typedef BOOL (WINAPI *PFNWGLSWAPINTERVALEXTPROC)(int);

typedef struct Win32_WGLState {
    HWND hwnd;
    HDC  hdc;
    HGLRC hglrc;

    int vsync;
    PFNWGLSWAPINTERVALEXTPROC wglSwapIntervalEXT;
} Win32_WGLState;

static Host_Result win32_wgl_set_pixel_format(HDC hdc)
{
    PIXELFORMATDESCRIPTOR pfd;
    int pf;

    memset(&pfd, 0, sizeof(pfd));
    pfd.nSize      = sizeof(pfd);
    pfd.nVersion   = 1;
    pfd.dwFlags    = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 8;
    pfd.iLayerType = PFD_MAIN_PLANE;

    pf = ChoosePixelFormat(hdc, &pfd);
    if (pf == 0) return HOSTA_ERROR_BACKEND;
    if (!SetPixelFormat(hdc, pf, &pfd)) return HOSTA_ERROR_BACKEND;

    return HOSTA_OK;
}

static Host_Result win32_wgl_create(Host_Window* owner_window, const Host_GfxDesc* desc, void** out_gfx_state)
{
    Win32_WGLState* st;
    Host_NativeHandle h;
    Host_Result r;
    HWND hwnd;
    HDC hdc;
    HGLRC hglrc;

    if (!owner_window || !out_gfx_state) return HOSTA_ERROR_ARGUMENT;

    r = host_window_query(owner_window, HOSTA_IID_WIN32_HWND, &h);
    if (r != HOSTA_OK || !h.ptr) return HOSTA_ERROR_BACKEND;

    hwnd = (HWND)h.ptr;

    hdc = GetDC(hwnd);
    if (!hdc) return HOSTA_ERROR_BACKEND;

    r = win32_wgl_set_pixel_format(hdc);
    if (r != HOSTA_OK) {
        ReleaseDC(hwnd, hdc);
        return r;
    }

    hglrc = wglCreateContext(hdc);
    if (!hglrc) {
        ReleaseDC(hwnd, hdc);
        return HOSTA_ERROR_BACKEND;
    }

    if (!wglMakeCurrent(hdc, hglrc)) {
        wglDeleteContext(hglrc);
        ReleaseDC(hwnd, hdc);
        return HOSTA_ERROR_BACKEND;
    }

    st = (Win32_WGLState*)malloc(sizeof(Win32_WGLState));
    if (!st) {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(hglrc);
        ReleaseDC(hwnd, hdc);
        return HOSTA_ERROR_OUT_OF_MEM;
    }

    memset(st, 0, sizeof(Win32_WGLState));
    st->hwnd = hwnd;
    st->hdc = hdc;
    st->hglrc = hglrc;
    st->vsync = desc ? desc->vsync : 0;

    /* Best-effort vsync (wglSwapIntervalEXT) */
    st->wglSwapIntervalEXT = (PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");
    if (st->wglSwapIntervalEXT) {
        st->wglSwapIntervalEXT(st->vsync ? 1 : 0);
    }

    *out_gfx_state = st;
    return HOSTA_OK;
}

static void win32_wgl_destroy(void* gfx_state)
{
    Win32_WGLState* st = (Win32_WGLState*)gfx_state;
    if (!st) return;

    if (st->hglrc) {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(st->hglrc);
        st->hglrc = NULL;
    }

    if (st->hdc && st->hwnd) {
        ReleaseDC(st->hwnd, st->hdc);
        st->hdc = NULL;
    }

    st->hwnd = NULL;

    free(st);
}

static Host_Result win32_wgl_resize(void* gfx_state, int w, int h)
{
    (void)gfx_state;
    (void)w;
    (void)h;
    return HOSTA_OK; /* no explicit resize needed */
}

static Host_Result win32_wgl_make_current(void* gfx_state)
{
    Win32_WGLState* st = (Win32_WGLState*)gfx_state;
    if (!st) return HOSTA_ERROR_ARGUMENT;
    if (!st->hdc || !st->hglrc) return HOSTA_ERROR_NOT_READY;
    if (!wglMakeCurrent(st->hdc, st->hglrc)) return HOSTA_ERROR_BACKEND;
    return HOSTA_OK;
}

static Host_Result win32_wgl_present(void* gfx_state)
{
    Win32_WGLState* st = (Win32_WGLState*)gfx_state;
    if (!st) return HOSTA_ERROR_ARGUMENT;
    if (!st->hdc) return HOSTA_ERROR_NOT_READY;
    SwapBuffers(st->hdc);
    return HOSTA_OK;
}

static Host_Result win32_wgl_lock_pixels(void* gfx_state, Host_PixelBuffer* out)
{
    (void)gfx_state;
    (void)out;
    return HOSTA_ERROR_UNSUPPORTED;
}

static void win32_wgl_unlock_pixels(void* gfx_state)
{
    (void)gfx_state;
}

static Host_Result win32_wgl_query(void* gfx_state, HostA_U32 iid, Host_NativeHandle* out)
{
    Win32_WGLState* st = (Win32_WGLState*)gfx_state;

    if (!st || !out) return HOSTA_ERROR_ARGUMENT;
    out->ptr = 0;
    out->uptr = 0;

    if (iid == HOSTA_IID_WIN32_HWND) {
        out->ptr = (void*)st->hwnd;
        out->uptr = (HostA_UPTR)st->hwnd;
        return HOSTA_OK;
    }

    if (iid == HOSTA_IID_WIN32_HDC) {
        out->ptr = (void*)st->hdc;
        out->uptr = (HostA_UPTR)st->hdc;
        return HOSTA_OK;
    }

    if (iid == HOSTA_IID_WIN32_HGLRC) {
        out->ptr = (void*)st->hglrc;
        out->uptr = (HostA_UPTR)st->hglrc;
        return HOSTA_OK;
    }

    return HOSTA_ERROR_UNSUPPORTED;
}

static const Host_GfxVTable g_win32_wgl_vt = {
    "win32_wgl",
    win32_wgl_create,
    win32_wgl_destroy,
    win32_wgl_resize,
    win32_wgl_make_current,
    win32_wgl_present,
    win32_wgl_lock_pixels,
    win32_wgl_unlock_pixels,
    win32_wgl_query
};

void hostaile_register_gfx_win32_wgl(void)
{
    host_register_gfx_backend(&g_win32_wgl_vt);
}

#else
#include "hostaile/hostaile_backend.h"
void hostaile_register_gfx_win32_wgl(void) { }
#endif
