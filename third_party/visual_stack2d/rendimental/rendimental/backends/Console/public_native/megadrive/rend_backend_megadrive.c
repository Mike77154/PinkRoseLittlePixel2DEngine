/* Canonical console presenter backend source. status: public-native | platform: megadrive | sdk: SGDK */
#include "../../../../rendimental_internal.h"
#include "../../common/rend_console_wave3_pixels.h"

#include <string.h>
#include <stdlib.h>

#if defined(RENDIMENTAL_CONSOLE_USE_SGDK)
#include <genesis.h>

typedef struct Ren_MegaDriveNative {
    unsigned char *indexed_frame;
    unsigned char *tile_bytes;
    unsigned short palette[16];
} Ren_MegaDriveNative;
#endif

typedef struct Ren_MegaDriveWindow {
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
} Ren_MegaDriveWindow;

static void ren__megadrive_attach(void *user, const Ren_SoftFB_View *view)
{
    Ren_MegaDriveWindow *w = (Ren_MegaDriveWindow*)user;
    if (!w) return;
    w->attached_view = view;
}

static Ren_Window *ren__megadrive_create(const Ren_WindowDesc *desc)
{
    Ren_MegaDriveWindow *w;
    int width = REN__WAVE3_MD_W;
    int height = REN__WAVE3_MD_H;
#if defined(RENDIMENTAL_CONSOLE_USE_SGDK)
    Ren_MegaDriveNative *native;
#endif
    if (desc) {
        if (desc->width > 0) width = desc->width;
        if (desc->height > 0) height = desc->height;
    }
    w = (Ren_MegaDriveWindow*)ren__malloc(sizeof(*w));
    if (!w) return 0;
    memset(w, 0, sizeof(*w));
    w->width = width;
    w->height = height;
    w->native_width = REN__WAVE3_MD_W;
    w->native_height = REN__WAVE3_MD_H;
    w->profile_name = "Mega Drive";
    w->attach.user = (void*)w;
    w->attach.attach = ren__megadrive_attach;
#if defined(RENDIMENTAL_CONSOLE_USE_SGDK)
    native = (Ren_MegaDriveNative*)malloc(sizeof(*native));
    if (!native) {
        ren__free(w);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    native->indexed_frame = (unsigned char*)malloc((size_t)REN__WAVE3_MD_W * (size_t)REN__WAVE3_MD_H);
    native->tile_bytes = (unsigned char*)malloc((size_t)REN__WAVE3_MD_GFX_BYTES);
    if (!native->indexed_frame || !native->tile_bytes) {
        if (native->indexed_frame) free(native->indexed_frame);
        if (native->tile_bytes) free(native->tile_bytes);
        free(native);
        ren__free(w);
        return 0;
    }
    memset(native->indexed_frame, 0, (size_t)REN__WAVE3_MD_W * (size_t)REN__WAVE3_MD_H);
    memset(native->tile_bytes, 0, (size_t)REN__WAVE3_MD_GFX_BYTES);
    ren__wave3_build_md_palette(native->palette);
    VDP_setScreenWidth320();
    PAL_setPalette(PAL0, native->palette, CPU);
    w->native_ctx = (void*)native;
    w->native_ready = 1;
#endif
    return (Ren_Window*)w;
}

static void ren__megadrive_destroy(Ren_Window *win)
{
    Ren_MegaDriveWindow *w = (Ren_MegaDriveWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_SGDK)
    Ren_MegaDriveNative *native;
#endif
    if (!w) return;
#if defined(RENDIMENTAL_CONSOLE_USE_SGDK)
    native = (Ren_MegaDriveNative*)w->native_ctx;
    if (native) {
        if (native->indexed_frame) free(native->indexed_frame);
        if (native->tile_bytes) free(native->tile_bytes);
        free(native);
    }
#endif
    ren__free(w);
}

static void ren__megadrive_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_MegaDriveWindow *w = (Ren_MegaDriveWindow*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

static void *ren__megadrive_get_native_handle(Ren_Window *win)
{
    Ren_MegaDriveWindow *w = (Ren_MegaDriveWindow*)win;
    return w ? (w->native_ctx ? w->native_ctx : (void*)w) : 0;
}

static void ren__megadrive_present(Ren_Window *win)
{
    Ren_MegaDriveWindow *w = (Ren_MegaDriveWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_SGDK)
    Ren_MegaDriveNative *native;
#endif
    if (!w || !w->attached_view || !w->attached_view->pixels_bgra) return;
#if defined(RENDIMENTAL_CONSOLE_USE_SGDK)
    native = (Ren_MegaDriveNative*)w->native_ctx;
    if (w->native_ready && native) {
        ren__wave3_scale_to_md_index(native->indexed_frame,
                                     REN__WAVE3_MD_W,
                                     REN__WAVE3_MD_H,
                                     w->attached_view);
        ren__wave3_pack_md_tiles(native->tile_bytes, native->indexed_frame);
        PAL_setPalette(PAL0, native->palette, CPU);
        VDP_loadTileData((const u32*)native->tile_bytes, TILE_USER_INDEX, REN__WAVE3_MD_TILE_COUNT, CPU);
        VDP_fillTileMapRectInc(BG_A,
                               TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                               0,
                               0,
                               REN__WAVE3_MD_TILE_W,
                               REN__WAVE3_MD_TILE_H);
        SYS_doVBlankProcess();
    }
#endif
    w->present_count++;
}

static void *ren__megadrive_query_interface(Ren_Window *win, const char *iid)
{
    Ren_MegaDriveWindow *w = (Ren_MegaDriveWindow*)win;
    if (!w || !iid) return 0;
    if (strcmp(iid, REN_IID_SOFTFB_ATTACH) == 0)
        return (void*)&w->attach;
    if (strcmp(iid, REN_IID_PROFILE_NAME) == 0)
        return (void*)w->profile_name;
    return 0;
}

static const Ren_WindowVTable g_megadrive_vt = {
    ren__megadrive_create,
    ren__megadrive_destroy,
    ren__megadrive_get_client_size,
    ren__megadrive_get_native_handle,
    ren__megadrive_present,
    ren__megadrive_query_interface
};

const Ren_WindowVTable *rendimental_megadrive_window_vtable(void)
{
    return &g_megadrive_vt;
}

Ren_Result rendimental_register_megadrive_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_megadrive_vt);
}
