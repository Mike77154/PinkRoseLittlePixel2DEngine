/* Canonical console presenter backend source. status: public-native | platform: snes | sdk: PVSnesLib */
#include "../../../../rendimental_internal.h"
#include "../../common/rend_console_wave3_pixels.h"

#include <string.h>
#include <stdlib.h>

#if defined(RENDIMENTAL_CONSOLE_USE_PVSNESLIB)
#include <snes.h>

typedef struct Ren_SNESNative {
    unsigned char *indexed_frame;
    unsigned char *tile_bytes;
    unsigned short *tilemap;
    unsigned short palette[256];
} Ren_SNESNative;
#endif

typedef struct Ren_SNESWindow {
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
} Ren_SNESWindow;

static void ren__snes_attach(void *user, const Ren_SoftFB_View *view)
{
    Ren_SNESWindow *w = (Ren_SNESWindow*)user;
    if (!w) return;
    w->attached_view = view;
}

static Ren_Window *ren__snes_create(const Ren_WindowDesc *desc)
{
    Ren_SNESWindow *w;
    int width = REN__WAVE3_SNES_W;
    int height = REN__WAVE3_SNES_H;
#if defined(RENDIMENTAL_CONSOLE_USE_PVSNESLIB)
    Ren_SNESNative *native;
#endif
    if (desc) {
        if (desc->width > 0) width = desc->width;
        if (desc->height > 0) height = desc->height;
    }
    w = (Ren_SNESWindow*)ren__malloc(sizeof(*w));
    if (!w) return 0;
    memset(w, 0, sizeof(*w));
    w->width = width;
    w->height = height;
    w->native_width = REN__WAVE3_SNES_W;
    w->native_height = REN__WAVE3_SNES_H;
    w->profile_name = "SNES";
    w->attach.user = (void*)w;
    w->attach.attach = ren__snes_attach;
#if defined(RENDIMENTAL_CONSOLE_USE_PVSNESLIB)
    native = (Ren_SNESNative*)malloc(sizeof(*native));
    if (!native) {
        ren__free(w);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    native->indexed_frame = (unsigned char*)malloc((size_t)REN__WAVE3_SNES_W * (size_t)REN__WAVE3_SNES_H);
    native->tile_bytes = (unsigned char*)malloc((size_t)REN__WAVE3_SNES_GFX_BYTES);
    native->tilemap = (unsigned short*)malloc((size_t)REN__WAVE3_SNES_MAP_BYTES);
    if (!native->indexed_frame || !native->tile_bytes || !native->tilemap) {
        if (native->indexed_frame) free(native->indexed_frame);
        if (native->tile_bytes) free(native->tile_bytes);
        if (native->tilemap) free(native->tilemap);
        free(native);
        ren__free(w);
        return 0;
    }
    memset(native->indexed_frame, 0, (size_t)REN__WAVE3_SNES_W * (size_t)REN__WAVE3_SNES_H);
    memset(native->tile_bytes, 0, (size_t)REN__WAVE3_SNES_GFX_BYTES);
    memset(native->tilemap, 0, (size_t)REN__WAVE3_SNES_MAP_BYTES);
    ren__wave3_build_snes_palette(native->palette);
    setMode(BG_MODE3, 0);
    bgSetDisable(1);
    bgSetDisable(2);
    bgSetMapPtr(0, 0x0000, SC_32x32);
    bgSetGfxPtr(0, 0x1000);
    WaitForVBlank();
    dmaCopyCGram((unsigned char*)native->palette, 0, 256 * 2);
    setScreenOn();
    w->native_ctx = (void*)native;
    w->native_ready = 1;
#endif
    return (Ren_Window*)w;
}

static void ren__snes_destroy(Ren_Window *win)
{
    Ren_SNESWindow *w = (Ren_SNESWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_PVSNESLIB)
    Ren_SNESNative *native;
#endif
    if (!w) return;
#if defined(RENDIMENTAL_CONSOLE_USE_PVSNESLIB)
    native = (Ren_SNESNative*)w->native_ctx;
    if (native) {
        if (native->indexed_frame) free(native->indexed_frame);
        if (native->tile_bytes) free(native->tile_bytes);
        if (native->tilemap) free(native->tilemap);
        free(native);
    }
#endif
    ren__free(w);
}

static void ren__snes_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_SNESWindow *w = (Ren_SNESWindow*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

static void *ren__snes_get_native_handle(Ren_Window *win)
{
    Ren_SNESWindow *w = (Ren_SNESWindow*)win;
    return w ? (w->native_ctx ? w->native_ctx : (void*)w) : 0;
}

static void ren__snes_present(Ren_Window *win)
{
    Ren_SNESWindow *w = (Ren_SNESWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_PVSNESLIB)
    Ren_SNESNative *native;
#endif
    if (!w || !w->attached_view || !w->attached_view->pixels_bgra) return;
#if defined(RENDIMENTAL_CONSOLE_USE_PVSNESLIB)
    native = (Ren_SNESNative*)w->native_ctx;
    if (w->native_ready && native) {
        ren__wave3_scale_to_index332(native->indexed_frame,
                                     REN__WAVE3_SNES_W,
                                     REN__WAVE3_SNES_H,
                                     w->attached_view);
        ren__wave3_pack_snes_tiles(native->tile_bytes, native->tilemap, native->indexed_frame);
        WaitForVBlank();
        dmaCopyCGram((unsigned char*)native->palette, 0, 256 * 2);
        dmaCopyVram(native->tile_bytes, 0x1000, REN__WAVE3_SNES_GFX_BYTES);
        dmaCopyVram((unsigned char*)native->tilemap, 0x0000, REN__WAVE3_SNES_MAP_BYTES);
    }
#endif
    w->present_count++;
}

static void *ren__snes_query_interface(Ren_Window *win, const char *iid)
{
    Ren_SNESWindow *w = (Ren_SNESWindow*)win;
    if (!w || !iid) return 0;
    if (strcmp(iid, REN_IID_SOFTFB_ATTACH) == 0)
        return (void*)&w->attach;
    if (strcmp(iid, REN_IID_PROFILE_NAME) == 0)
        return (void*)w->profile_name;
    return 0;
}

static const Ren_WindowVTable g_snes_vt = {
    ren__snes_create,
    ren__snes_destroy,
    ren__snes_get_client_size,
    ren__snes_get_native_handle,
    ren__snes_present,
    ren__snes_query_interface
};

const Ren_WindowVTable *rendimental_snes_window_vtable(void)
{
    return &g_snes_vt;
}

Ren_Result rendimental_register_snes_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_snes_vt);
}
