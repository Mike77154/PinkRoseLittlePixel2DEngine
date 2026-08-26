/* Canonical console presenter backend source. status: public-native | platform: gb | sdk: GBDK-2020 */
#include "../../../../rendimental_internal.h"
#include "../../common/rend_console_wave4_pixels.h"

#include <string.h>
#include <stdlib.h>

#if defined(RENDIMENTAL_CONSOLE_USE_GBDK)
#include <gbdk/platform.h>

typedef struct Ren_GBNative {
    unsigned char chr[REN__WAVE4_GBDK_CHR_BYTES];
    unsigned char map[REN__WAVE4_GB_MAP_BYTES];
    unsigned char attrs[REN__WAVE4_GB_MAP_BYTES];
} Ren_GBNative;
#endif

typedef struct Ren_GBWindow {
    Ren_Window base;
    int width;
    int height;
    int native_width;
    int native_height;
    int native_ready;
    const char *profile_name;
    const Ren_SoftFB_View *attached_view;
    Ren_SoftFB_Attach attach;
    void *native_ctx;
    unsigned long present_count;
} Ren_GBWindow;

static void ren__gb_attach(void *user, const Ren_SoftFB_View *view)
{
    Ren_GBWindow *w = (Ren_GBWindow*)user;
    if (!w) return;
    w->attached_view = view;
}

static Ren_Window *ren__gb_create(const Ren_WindowDesc *desc)
{
    Ren_GBWindow *w;
#if defined(RENDIMENTAL_CONSOLE_USE_GBDK)
    Ren_GBNative *native;
#endif
    int width = REN__WAVE4_GB_W;
    int height = REN__WAVE4_GB_H;
    if (desc) {
        if (desc->width > 0) width = desc->width;
        if (desc->height > 0) height = desc->height;
    }
    w = (Ren_GBWindow*)ren__malloc(sizeof(*w));
    if (!w) return 0;
    memset(w, 0, sizeof(*w));
    w->width = width;
    w->height = height;
    w->native_width = REN__WAVE4_GB_W;
    w->native_height = REN__WAVE4_GB_H;
    w->profile_name = "Game Boy";
    w->attach.user = (void*)w;
    w->attach.attach = ren__gb_attach;
#if defined(RENDIMENTAL_CONSOLE_USE_GBDK)
    native = (Ren_GBNative*)malloc(sizeof(*native));
    if (!native) {
        ren__free(w);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    display_off();
    SHOW_BKG;
    DISPLAY_ON;
    w->native_ctx = (void*)native;
    w->native_ready = 1;
#endif
    return (Ren_Window*)w;
}

static void ren__gb_destroy(Ren_Window *win)
{
    Ren_GBWindow *w = (Ren_GBWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_GBDK)
    Ren_GBNative *native;
#endif
    if (!w) return;
#if defined(RENDIMENTAL_CONSOLE_USE_GBDK)
    native = (Ren_GBNative*)w->native_ctx;
    if (native) free(native);
#endif
    ren__free(w);
}

static void ren__gb_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_GBWindow *w = (Ren_GBWindow*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

static void *ren__gb_get_native_handle(Ren_Window *win)
{
    Ren_GBWindow *w = (Ren_GBWindow*)win;
    return w ? (w->native_ctx ? w->native_ctx : (void*)w) : 0;
}

static void ren__gb_present(Ren_Window *win)
{
    Ren_GBWindow *w = (Ren_GBWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_GBDK)
    Ren_GBNative *native;
#endif
    if (!w || !w->attached_view || !w->attached_view->pixels_bgra) return;
#if defined(RENDIMENTAL_CONSOLE_USE_GBDK)
    native = (Ren_GBNative*)w->native_ctx;
    if (w->native_ready && native) {
        int unique_tiles = 0;
        memset(native->attrs, 0, sizeof(native->attrs));
        ren__wave4_pack_gbdk_tiles_from_view(native->chr,
                                             REN__WAVE4_GBDK_MAX_TILES,
                                             native->map,
                                             REN__WAVE4_GB_MAP_W,
                                             REN__WAVE4_GB_MAP_H,
                                             w->attached_view,
                                             &unique_tiles);
        vsync();
        set_bkg_data(0u, (unsigned char)unique_tiles, native->chr);
        set_bkg_tiles(0u, 0u, REN__WAVE4_GB_MAP_W, REN__WAVE4_GB_MAP_H, native->map);
        set_bkg_attributes(0u, 0u, REN__WAVE4_GB_MAP_W, REN__WAVE4_GB_MAP_H, native->attrs);
        SHOW_BKG;
    }
#endif
    w->present_count++;
}

static void *ren__gb_query_interface(Ren_Window *win, const char *iid)
{
    Ren_GBWindow *w = (Ren_GBWindow*)win;
    if (!w || !iid) return 0;
    if (strcmp(iid, REN_IID_SOFTFB_ATTACH) == 0)
        return (void*)&w->attach;
    if (strcmp(iid, REN_IID_PROFILE_NAME) == 0)
        return (void*)w->profile_name;
    return 0;
}

static const Ren_WindowVTable g_gb_vt = {
    ren__gb_create,
    ren__gb_destroy,
    ren__gb_get_client_size,
    ren__gb_get_native_handle,
    ren__gb_present,
    ren__gb_query_interface
};

const Ren_WindowVTable *rendimental_gb_window_vtable(void)
{
    return &g_gb_vt;
}

Ren_Result rendimental_register_gb_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_gb_vt);
}
