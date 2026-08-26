/* Canonical console presenter backend source. status: public-native | platform: dreamcast | sdk: KallistiOS */
#include "../../../../rendimental_internal.h"
#include "../../common/rend_console_wave1_pixels.h"

#include <string.h>

#if defined(RENDIMENTAL_CONSOLE_USE_KOS)
#include <kos.h>
#endif

typedef struct Ren_DreamcastWindow {
    Ren_Window base;
    int width;
    int height;
    int native_width;
    int native_height;
    int native_ready;
    const char *profile_name;
    const Ren_SoftFB_View *attached_view;
    Ren_SoftFB_Attach attach;
    unsigned long present_count;
} Ren_DreamcastWindow;

static void ren__dreamcast_attach(void *user, const Ren_SoftFB_View *view)
{
    Ren_DreamcastWindow *w = (Ren_DreamcastWindow*)user;
    if (!w) return;
    w->attached_view = view;
}

static Ren_Window *ren__dreamcast_create(const Ren_WindowDesc *desc)
{
    Ren_DreamcastWindow *w;
    int width = 320;
    int height = 240;

    if (desc) {
        if (desc->width > 0) width = desc->width;
        if (desc->height > 0) height = desc->height;
    }

    w = (Ren_DreamcastWindow*)ren__malloc(sizeof(Ren_DreamcastWindow));
    if (!w) return 0;
    memset(w, 0, sizeof(*w));
    w->width = width;
    w->height = height;
    w->native_width = (width <= 320 && height <= 240) ? 320 : 640;
    w->native_height = (width <= 320 && height <= 240) ? 240 : 480;
    w->profile_name = "Dreamcast";
    w->attach.user = (void*)w;
    w->attach.attach = ren__dreamcast_attach;

#if defined(RENDIMENTAL_CONSOLE_USE_KOS)
    vid_set_mode(((w->native_width <= 320) ? DM_320x240 : DM_640x480) | DM_MULTIBUFFER,
                 PM_RGB565);
    w->native_ready = 1;
#endif
    return (Ren_Window*)w;
}

static void ren__dreamcast_destroy(Ren_Window *win)
{
    if (!win) return;
    ren__free(win);
}

static void ren__dreamcast_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_DreamcastWindow *w = (Ren_DreamcastWindow*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

static void *ren__dreamcast_get_native_handle(Ren_Window *win)
{
    return (void*)win;
}

static void ren__dreamcast_present(Ren_Window *win)
{
    Ren_DreamcastWindow *w = (Ren_DreamcastWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_KOS)
    unsigned short *dst;
#endif
    if (!w || !w->attached_view || !w->attached_view->pixels_bgra) return;

#if defined(RENDIMENTAL_CONSOLE_USE_KOS)
    if (!w->native_ready) return;
    dst = (unsigned short*)vram_s;
    if (!dst) return;
    ren__wave1_blit_view_rgb565(dst,
                                w->native_width,
                                w->native_height,
                                w->native_width,
                                w->attached_view);
    vid_flip(-1);
#endif
    w->present_count++;
}

static void *ren__dreamcast_query_interface(Ren_Window *win, const char *iid)
{
    Ren_DreamcastWindow *w = (Ren_DreamcastWindow*)win;
    if (!w || !iid) return 0;
    if (strcmp(iid, REN_IID_SOFTFB_ATTACH) == 0)
        return (void*)&w->attach;
    if (strcmp(iid, REN_IID_PROFILE_NAME) == 0)
        return (void*)w->profile_name;
    return 0;
}

static const Ren_WindowVTable g_dreamcast_vt = {
    ren__dreamcast_create,
    ren__dreamcast_destroy,
    ren__dreamcast_get_client_size,
    ren__dreamcast_get_native_handle,
    ren__dreamcast_present,
    ren__dreamcast_query_interface
};

const Ren_WindowVTable *rendimental_dreamcast_window_vtable(void)
{
    return &g_dreamcast_vt;
}

Ren_Result rendimental_register_dreamcast_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_dreamcast_vt);
}
