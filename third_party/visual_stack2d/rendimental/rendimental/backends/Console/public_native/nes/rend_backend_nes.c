/* Canonical console presenter backend source. status: public-native | platform: nes | sdk: GBDK-2020 */
#include "../../../../rendimental_internal.h"
#include "../../common/rend_console_wave4_pixels.h"

#include <string.h>
#include <stdlib.h>

#if defined(RENDIMENTAL_CONSOLE_USE_GBDK)
#include <gbdk/platform.h>

typedef struct Ren_NESNative {
    unsigned char chr[REN__WAVE4_GBDK_CHR_BYTES];
    unsigned char map[REN__WAVE4_NES_MAP_BYTES];
    unsigned char attrs[REN__WAVE4_NES_MAP_BYTES];
} Ren_NESNative;
#endif

typedef struct Ren_NESWindow {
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
} Ren_NESWindow;

static void ren__nes_attach(void *user, const Ren_SoftFB_View *view)
{
    Ren_NESWindow *w = (Ren_NESWindow*)user;
    if (!w) return;
    w->attached_view = view;
}

static Ren_Window *ren__nes_create(const Ren_WindowDesc *desc)
{
    Ren_NESWindow *w;
#if defined(RENDIMENTAL_CONSOLE_USE_GBDK)
    Ren_NESNative *native;
#endif
    int width = REN__WAVE4_NES_W;
    int height = REN__WAVE4_NES_H;
    if (desc) {
        if (desc->width > 0) width = desc->width;
        if (desc->height > 0) height = desc->height;
    }
    w = (Ren_NESWindow*)ren__malloc(sizeof(*w));
    if (!w) return 0;
    memset(w, 0, sizeof(*w));
    w->width = width;
    w->height = height;
    w->native_width = REN__WAVE4_NES_W;
    w->native_height = REN__WAVE4_NES_H;
    w->profile_name = "NES";
    w->attach.user = (void*)w;
    w->attach.attach = ren__nes_attach;
#if defined(RENDIMENTAL_CONSOLE_USE_GBDK)
    native = (Ren_NESNative*)malloc(sizeof(*native));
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

static void ren__nes_destroy(Ren_Window *win)
{
    Ren_NESWindow *w = (Ren_NESWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_GBDK)
    Ren_NESNative *native;
#endif
    if (!w) return;
#if defined(RENDIMENTAL_CONSOLE_USE_GBDK)
    native = (Ren_NESNative*)w->native_ctx;
    if (native) free(native);
#endif
    ren__free(w);
}

static void ren__nes_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_NESWindow *w = (Ren_NESWindow*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

static void *ren__nes_get_native_handle(Ren_Window *win)
{
    Ren_NESWindow *w = (Ren_NESWindow*)win;
    return w ? (w->native_ctx ? w->native_ctx : (void*)w) : 0;
}

static void ren__nes_present(Ren_Window *win)
{
    Ren_NESWindow *w = (Ren_NESWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_GBDK)
    Ren_NESNative *native;
#endif
    if (!w || !w->attached_view || !w->attached_view->pixels_bgra) return;
#if defined(RENDIMENTAL_CONSOLE_USE_GBDK)
    native = (Ren_NESNative*)w->native_ctx;
    if (w->native_ready && native) {
        int unique_tiles = 0;
        memset(native->attrs, 0, sizeof(native->attrs));
        ren__wave4_pack_gbdk_tiles_from_view(native->chr,
                                             REN__WAVE4_GBDK_MAX_TILES,
                                             native->map,
                                             REN__WAVE4_NES_MAP_W,
                                             REN__WAVE4_NES_MAP_H,
                                             w->attached_view,
                                             &unique_tiles);
        vsync();
        set_bkg_data(0u, (unsigned char)unique_tiles, native->chr);
        set_bkg_tiles(0u, 0u, REN__WAVE4_NES_MAP_W, REN__WAVE4_NES_MAP_H, native->map);
        set_bkg_attributes(0u, 0u, REN__WAVE4_NES_MAP_W, REN__WAVE4_NES_MAP_H, native->attrs);
        SHOW_BKG;
    }
#endif
    w->present_count++;
}

static void *ren__nes_query_interface(Ren_Window *win, const char *iid)
{
    Ren_NESWindow *w = (Ren_NESWindow*)win;
    if (!w || !iid) return 0;
    if (strcmp(iid, REN_IID_SOFTFB_ATTACH) == 0)
        return (void*)&w->attach;
    if (strcmp(iid, REN_IID_PROFILE_NAME) == 0)
        return (void*)w->profile_name;
    return 0;
}

static const Ren_WindowVTable g_nes_vt = {
    ren__nes_create,
    ren__nes_destroy,
    ren__nes_get_client_size,
    ren__nes_get_native_handle,
    ren__nes_present,
    ren__nes_query_interface
};

const Ren_WindowVTable *rendimental_nes_window_vtable(void)
{
    return &g_nes_vt;
}

Ren_Result rendimental_register_nes_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_nes_vt);
}
