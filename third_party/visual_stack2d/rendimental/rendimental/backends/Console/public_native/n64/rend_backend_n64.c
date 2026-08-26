/* Canonical console presenter backend source. status: public-native | platform: n64 | sdk: Libdragon */
#include "../../../../rendimental_internal.h"
#include "../../common/rend_console_wave1_pixels.h"

#include <string.h>

#if defined(RENDIMENTAL_CONSOLE_USE_LIBDRAGON)
#include <libdragon.h>
#endif

typedef struct Ren_N64Window {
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
} Ren_N64Window;

static void ren__n64_attach(void *user, const Ren_SoftFB_View *view)
{
    Ren_N64Window *w = (Ren_N64Window*)user;
    if (!w) return;
    w->attached_view = view;
}

static Ren_Window *ren__n64_create(const Ren_WindowDesc *desc)
{
    Ren_N64Window *w;
    int width = 320;
    int height = 240;

    if (desc) {
        if (desc->width > 0) width = desc->width;
        if (desc->height > 0) height = desc->height;
    }

    w = (Ren_N64Window*)ren__malloc(sizeof(Ren_N64Window));
    if (!w) return 0;
    memset(w, 0, sizeof(*w));
    w->width = width;
    w->height = height;
    w->native_width = (width <= 320 && height <= 240) ? 320 : 640;
    w->native_height = (width <= 320 && height <= 240) ? 240 : 480;
    w->profile_name = "Nintendo 64";
    w->attach.user = (void*)w;
    w->attach.attach = ren__n64_attach;

#if defined(RENDIMENTAL_CONSOLE_USE_LIBDRAGON)
    display_init((w->native_width <= 320) ? RESOLUTION_320x240 : RESOLUTION_640x480,
                 DEPTH_16_BPP,
                 2,
                 GAMMA_NONE,
                 FILTERS_DISABLED);
    w->native_ready = 1;
#endif
    return (Ren_Window*)w;
}

static void ren__n64_destroy(Ren_Window *win)
{
    Ren_N64Window *w = (Ren_N64Window*)win;
    if (!w) return;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBDRAGON)
    if (w->native_ready) {
        display_close();
        w->native_ready = 0;
    }
#endif
    ren__free(w);
}

static void ren__n64_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_N64Window *w = (Ren_N64Window*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

static void *ren__n64_get_native_handle(Ren_Window *win)
{
    return (void*)win;
}

static void ren__n64_present(Ren_Window *win)
{
    Ren_N64Window *w = (Ren_N64Window*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBDRAGON)
    surface_t *surf;
    int dst_stride_pixels;
#endif
    if (!w || !w->attached_view || !w->attached_view->pixels_bgra) return;

#if defined(RENDIMENTAL_CONSOLE_USE_LIBDRAGON)
    if (!w->native_ready) return;
    surf = display_get();
    if (!surf || !surf->buffer) return;
    if (surface_get_format(surf) != FMT_RGBA16) return;
    dst_stride_pixels = (int)(surf->stride / 2);
    ren__wave1_blit_view_rgba5551((unsigned short*)surf->buffer,
                                  (int)surf->width,
                                  (int)surf->height,
                                  dst_stride_pixels,
                                  w->attached_view);
    display_show(surf);
#endif
    w->present_count++;
}

static void *ren__n64_query_interface(Ren_Window *win, const char *iid)
{
    Ren_N64Window *w = (Ren_N64Window*)win;
    if (!w || !iid) return 0;
    if (strcmp(iid, REN_IID_SOFTFB_ATTACH) == 0)
        return (void*)&w->attach;
    if (strcmp(iid, REN_IID_PROFILE_NAME) == 0)
        return (void*)w->profile_name;
    return 0;
}

static const Ren_WindowVTable g_n64_vt = {
    ren__n64_create,
    ren__n64_destroy,
    ren__n64_get_client_size,
    ren__n64_get_native_handle,
    ren__n64_present,
    ren__n64_query_interface
};

const Ren_WindowVTable *rendimental_n64_window_vtable(void)
{
    return &g_n64_vt;
}

Ren_Result rendimental_register_n64_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_n64_vt);
}
