/* hostaile_x11_native.h - Optional X11 native helpers (requires Xlib headers)
 *
 * This header is OPTIONAL. The core HostAile API does not include X11 headers.
 */

#ifndef HOSTAILE_X11_NATIVE_H
#define HOSTAILE_X11_NATIVE_H

#if defined(_WIN32) || defined(__APPLE__)
#error "hostaile_x11_native.h is intended for X11 on Unix-like systems (non-Apple)."
#endif

#include <X11/Xlib.h>

#include "../hostaile.h"

#ifdef __cplusplus
extern "C" {
#endif

static __inline Host_Result host_x11_get_display(Host_Window* w, Display** out_display)
{
    Host_NativeHandle h;
    Host_Result r;

    if (!out_display) return HOSTA_ERROR_ARGUMENT;
    r = host_window_query(w, HOSTA_IID_X11_DISPLAY, &h);
    if (r != HOSTA_OK) return r;
    *out_display = (Display*)h.ptr;
    return HOSTA_OK;
}

static __inline Host_Result host_x11_get_window(Host_Window* w, Window* out_window)
{
    Host_NativeHandle h;
    Host_Result r;

    if (!out_window) return HOSTA_ERROR_ARGUMENT;
    r = host_window_query(w, HOSTA_IID_X11_WINDOW, &h);
    if (r != HOSTA_OK) return r;
    *out_window = (Window)h.uptr;
    return HOSTA_OK;
}

#ifdef __cplusplus
}
#endif

#endif /* HOSTAILE_X11_NATIVE_H */
