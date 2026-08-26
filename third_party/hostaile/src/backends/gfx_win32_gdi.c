/* gfx_win32_gdi.c - Win32 GDI software presenter backend */

#if defined(_WIN32)

#include <windows.h>
#include <stdlib.h>
#include <string.h>

#include "hostaile/hostaile_backend.h"

typedef struct Win32_GDIState {
    HWND hwnd;
    HDC  hdc_window;

    HDC     hdc_mem;
    HBITMAP hbmp;
    BITMAPINFO bmi;
    void* bits;

    int width;
    int height;
    int stride_bytes;
} Win32_GDIState;

static void win32_gdi_release(Win32_GDIState* st)
{
    if (!st) return;

    if (st->hbmp) {
        DeleteObject(st->hbmp);
        st->hbmp = NULL;
    }
    if (st->hdc_mem) {
        DeleteDC(st->hdc_mem);
        st->hdc_mem = NULL;
    }
    if (st->hdc_window && st->hwnd) {
        ReleaseDC(st->hwnd, st->hdc_window);
        st->hdc_window = NULL;
    }
    st->bits = NULL;
    st->width = 0;
    st->height = 0;
    st->stride_bytes = 0;
}

static Host_Result win32_gdi_alloc_surface(Win32_GDIState* st, int w, int h)
{
    void* bits;
    HBITMAP hbmp;
    HDC hdc_mem;

    if (!st) return HOSTA_ERROR_ARGUMENT;
    if (w <= 0 || h <= 0) return HOSTA_ERROR_ARGUMENT;

    /* Release previous */
    if (st->hbmp) {
        DeleteObject(st->hbmp);
        st->hbmp = NULL;
    }
    st->bits = NULL;

    memset(&st->bmi, 0, sizeof(st->bmi));
    st->bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    st->bmi.bmiHeader.biWidth = w;
    st->bmi.bmiHeader.biHeight = -h; /* top-down */
    st->bmi.bmiHeader.biPlanes = 1;
    st->bmi.bmiHeader.biBitCount = 32;
    st->bmi.bmiHeader.biCompression = BI_RGB;

    /* Ensure we have a mem DC */
    if (!st->hdc_mem) {
        hdc_mem = CreateCompatibleDC(st->hdc_window);
        if (!hdc_mem) return HOSTA_ERROR_BACKEND;
        st->hdc_mem = hdc_mem;
    }

    hbmp = CreateDIBSection(st->hdc_window, &st->bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!hbmp || !bits) {
        return HOSTA_ERROR_BACKEND;
    }

    SelectObject(st->hdc_mem, hbmp);

    st->hbmp = hbmp;
    st->bits = bits;
    st->width = w;
    st->height = h;
    st->stride_bytes = w * 4;

    /* Clear */
    memset(st->bits, 0, (size_t)st->stride_bytes * (size_t)st->height);

    return HOSTA_OK;
}

static Host_Result win32_gdi_create(Host_Window* owner_window, const Host_GfxDesc* desc, void** out_gfx_state)
{
    Win32_GDIState* st;
    Host_NativeHandle h;
    Host_Result r;
    int cw, ch;

    (void)desc;

    if (!owner_window || !out_gfx_state) return HOSTA_ERROR_ARGUMENT;

    r = host_window_query(owner_window, HOSTA_IID_WIN32_HWND, &h);
    if (r != HOSTA_OK || !h.ptr) return HOSTA_ERROR_BACKEND;

    st = (Win32_GDIState*)malloc(sizeof(Win32_GDIState));
    if (!st) return HOSTA_ERROR_OUT_OF_MEM;
    memset(st, 0, sizeof(Win32_GDIState));

    st->hwnd = (HWND)h.ptr;
    st->hdc_window = GetDC(st->hwnd);
    if (!st->hdc_window) {
        free(st);
        return HOSTA_ERROR_BACKEND;
    }

    host_window_get_client_size(owner_window, &cw, &ch);
    if (cw <= 0) cw = 1;
    if (ch <= 0) ch = 1;

    r = win32_gdi_alloc_surface(st, cw, ch);
    if (r != HOSTA_OK) {
        win32_gdi_release(st);
        free(st);
        return r;
    }

    *out_gfx_state = st;
    return HOSTA_OK;
}

static void win32_gdi_destroy(void* gfx_state)
{
    Win32_GDIState* st = (Win32_GDIState*)gfx_state;
    if (!st) return;
    win32_gdi_release(st);
    free(st);
}

static Host_Result win32_gdi_resize(void* gfx_state, int w, int h)
{
    Win32_GDIState* st = (Win32_GDIState*)gfx_state;
    if (!st) return HOSTA_ERROR_ARGUMENT;
    if (w <= 0 || h <= 0) return HOSTA_ERROR_ARGUMENT;
    return win32_gdi_alloc_surface(st, w, h);
}

static Host_Result win32_gdi_make_current(void* gfx_state)
{
    (void)gfx_state;
    return HOSTA_OK; /* no-op */
}

static Host_Result win32_gdi_present(void* gfx_state)
{
    Win32_GDIState* st = (Win32_GDIState*)gfx_state;
    if (!st) return HOSTA_ERROR_ARGUMENT;
    if (!st->bits) return HOSTA_ERROR_NOT_READY;

    /* StretchDIBits blits directly from bits buffer. */
    StretchDIBits(
        st->hdc_window,
        0, 0, st->width, st->height,
        0, 0, st->width, st->height,
        st->bits,
        &st->bmi,
        DIB_RGB_COLORS,
        SRCCOPY
    );

    GdiFlush();
    return HOSTA_OK;
}

static Host_Result win32_gdi_lock_pixels(void* gfx_state, Host_PixelBuffer* out)
{
    Win32_GDIState* st = (Win32_GDIState*)gfx_state;
    if (!st || !out) return HOSTA_ERROR_ARGUMENT;
    if (!st->bits) return HOSTA_ERROR_NOT_READY;

    out->pixels = st->bits;
    out->width = st->width;
    out->height = st->height;
    out->stride_bytes = st->stride_bytes;
    out->format_fourcc = HOSTA_PIXFMT_BGRA32;
    return HOSTA_OK;
}

static void win32_gdi_unlock_pixels(void* gfx_state)
{
    (void)gfx_state;
}

static Host_Result win32_gdi_query(void* gfx_state, HostA_U32 iid, Host_NativeHandle* out)
{
    Win32_GDIState* st = (Win32_GDIState*)gfx_state;

    if (!st || !out) return HOSTA_ERROR_ARGUMENT;
    out->ptr = 0;
    out->uptr = 0;

    if (iid == HOSTA_IID_WIN32_HWND) {
        out->ptr = (void*)st->hwnd;
        out->uptr = (HostA_UPTR)st->hwnd;
        return HOSTA_OK;
    }

    if (iid == HOSTA_IID_WIN32_HDC) {
        out->ptr = (void*)st->hdc_window;
        out->uptr = (HostA_UPTR)st->hdc_window;
        return HOSTA_OK;
    }

    return HOSTA_ERROR_UNSUPPORTED;
}

static const Host_GfxVTable g_win32_gdi_vt = {
    "win32_gdi",
    win32_gdi_create,
    win32_gdi_destroy,
    win32_gdi_resize,
    win32_gdi_make_current,
    win32_gdi_present,
    win32_gdi_lock_pixels,
    win32_gdi_unlock_pixels,
    win32_gdi_query
};

void hostaile_register_gfx_win32_gdi(void)
{
    host_register_gfx_backend(&g_win32_gdi_vt);
}

#else
#include "hostaile/hostaile_backend.h"
void hostaile_register_gfx_win32_gdi(void) { }
#endif
