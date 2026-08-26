/* hostaile_win32_native.h - Optional Win32 native helpers (requires windows.h)
 *
 * This header is OPTIONAL. The core HostAile API does not include windows.h.
 */

#ifndef HOSTAILE_WIN32_NATIVE_H
#define HOSTAILE_WIN32_NATIVE_H

#if !defined(_WIN32)
#error "hostaile_win32_native.h is only available on Windows."
#endif

#include <windows.h>

#include "../hostaile.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Typed helpers around host_window_query / host_gfx_query */

static __inline Host_Result host_win32_get_hwnd(Host_Window* w, HWND* out_hwnd)
{
    Host_NativeHandle h;
    Host_Result r;

    if (!out_hwnd) return HOSTA_ERROR_ARGUMENT;
    r = host_window_query(w, HOSTA_IID_WIN32_HWND, &h);
    if (r != HOSTA_OK) return r;
    *out_hwnd = (HWND)h.ptr;
    return HOSTA_OK;
}

static __inline Host_Result host_win32_get_hdc(Host_Gfx* g, HDC* out_hdc)
{
    Host_NativeHandle h;
    Host_Result r;

    if (!out_hdc) return HOSTA_ERROR_ARGUMENT;
    r = host_gfx_query(g, HOSTA_IID_WIN32_HDC, &h);
    if (r != HOSTA_OK) return r;
    *out_hdc = (HDC)h.ptr;
    return HOSTA_OK;
}

static __inline Host_Result host_win32_get_hglrc(Host_Gfx* g, HGLRC* out_hglrc)
{
    Host_NativeHandle h;
    Host_Result r;

    if (!out_hglrc) return HOSTA_ERROR_ARGUMENT;
    r = host_gfx_query(g, HOSTA_IID_WIN32_HGLRC, &h);
    if (r != HOSTA_OK) return r;
    *out_hglrc = (HGLRC)h.ptr;
    return HOSTA_OK;
}

#ifdef __cplusplus
}
#endif

#endif /* HOSTAILE_WIN32_NATIVE_H */
