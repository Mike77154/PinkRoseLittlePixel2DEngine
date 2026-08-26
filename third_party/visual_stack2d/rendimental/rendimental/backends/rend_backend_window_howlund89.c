/* rend_backend_window_howlund89.c
 * Rendimental window adapter for Howlund Window Maker 89.
 *
 * OS-agnostic and fixed-capacity. The host registers a HOWM89 backend
 * (Win32/X11/Cocoa/custom) before Rendimental creates a native window.
 */

#include "rendimental_internal.h"
#include "howm89.h"

#ifndef REN_HOWM89_MAX_WINDOWS
#define REN_HOWM89_MAX_WINDOWS HOWM89_MAX_WINDOWS
#endif

typedef struct Ren_Window_Howm89 {
    Ren_Window base;
    HOWM89_Window *window;
    int used;
} Ren_Window_Howm89;

static Ren_Window_Howm89 g_howlund_windows[REN_HOWM89_MAX_WINDOWS];

static Ren_Window_Howm89 *howm_wrap_alloc(void)
{
    int i;
    Ren_Window_Howm89 *w;
    for (i = 0; i < REN_HOWM89_MAX_WINDOWS; ++i) {
        w = &g_howlund_windows[i];
        if (!w->used) {
            w->base.vt = 0;
            w->base.impl = 0;
            w->window = 0;
            w->used = 1;
            return w;
        }
    }
    return 0;
}

static void howm_wrap_release(Ren_Window_Howm89 *w)
{
    if (!w) return;
    w->base.vt = 0;
    w->base.impl = 0;
    w->window = 0;
    w->used = 0;
}

static Ren_Window *howm_win_create(const Ren_WindowDesc *desc)
{
    Ren_Window_Howm89 *w;
    HOWM89_WindowDesc hd;
    const char *title;
    int width;
    int height;
    title = (desc && desc->title) ? desc->title : "Rendimental";
    width = (desc && desc->width > 0) ? desc->width : 640;
    height = (desc && desc->height > 0) ? desc->height : 480;
    if (!howm89_backend_is_registered()) return 0;
    if (howm89_library_init() != HOWM89_OK) return 0;
    w = howm_wrap_alloc();
    if (!w) return 0;
    howm89_window_desc_defaults(&hd);
    hd.title = title;
    hd.width = width;
    hd.height = height;
    if (desc && desc->fullscreen) hd.flags |= HOWM89_WINDOW_FULLSCREEN;
    w->window = howm89_window_create_ex(&hd);
    if (!w->window) {
        howm_wrap_release(w);
        return 0;
    }
    return (Ren_Window *)w;
}

static void howm_win_destroy(Ren_Window *win)
{
    Ren_Window_Howm89 *w;
    w = (Ren_Window_Howm89 *)win;
    if (!w || !w->used) return;
    if (w->window) howm89_window_destroy(w->window);
    howm_wrap_release(w);
}

static void howm_win_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_Window_Howm89 *w;
    int ww;
    int hh;
    if (!out_w || !out_h) return;
    *out_w = 0;
    *out_h = 0;
    w = (Ren_Window_Howm89 *)win;
    if (!w || !w->used || !w->window) return;
    ww = 0;
    hh = 0;
    if (howm89_window_get_size(w->window, &ww, &hh) == HOWM89_OK) {
        *out_w = ww;
        *out_h = hh;
    }
}

static void *howm_win_get_native_handle(Ren_Window *win)
{
    Ren_Window_Howm89 *w;
    w = (Ren_Window_Howm89 *)win;
    if (!w || !w->used || !w->window) return 0;
    return howm89_window_get_native_handle(w->window);
}

static void howm_win_present(Ren_Window *win)
{
    (void)win;
}

static void *howm_win_query_interface(Ren_Window *win, const char *iid)
{
    (void)win;
    (void)iid;
    return 0;
}

static const Ren_WindowVTable g_howlund89_vt = {
    howm_win_create,
    howm_win_destroy,
    howm_win_get_client_size,
    howm_win_get_native_handle,
    howm_win_present,
    howm_win_query_interface
};

const Ren_WindowVTable *rendimental_howlund89_window_vtable(void)
{
    return &g_howlund89_vt;
}
