/* Canonical console presenter backend source. status: public-native | platform: nds | sdk: libnds / BlocksDS */
#include "../../../../rendimental_internal.h"
#include "../../common/rend_console_wave4_pixels.h"

#include <string.h>
#include <stdlib.h>

#if defined(RENDIMENTAL_CONSOLE_USE_LIBNDS)
#include <nds.h>

typedef struct Ren_NDSNative {
    int bg;
    unsigned short *pixels;
} Ren_NDSNative;
#endif

typedef struct Ren_NDSWindow {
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
} Ren_NDSWindow;

static void ren__nds_attach(void *user, const Ren_SoftFB_View *view)
{
    Ren_NDSWindow *w = (Ren_NDSWindow*)user;
    if (!w) return;
    w->attached_view = view;
}

static Ren_Window *ren__nds_create(const Ren_WindowDesc *desc)
{
    Ren_NDSWindow *w;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBNDS)
    Ren_NDSNative *native;
#endif
    int width = REN__WAVE4_NDS_W;
    int height = REN__WAVE4_NDS_H;
    if (desc) {
        if (desc->width > 0) width = desc->width;
        if (desc->height > 0) height = desc->height;
    }
    w = (Ren_NDSWindow*)ren__malloc(sizeof(*w));
    if (!w) return 0;
    memset(w, 0, sizeof(*w));
    w->width = width;
    w->height = height;
    w->native_width = REN__WAVE4_NDS_W;
    w->native_height = REN__WAVE4_NDS_H;
    w->profile_name = "Nintendo DS";
    w->attach.user = (void*)w;
    w->attach.attach = ren__nds_attach;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBNDS)
    native = (Ren_NDSNative*)malloc(sizeof(*native));
    if (!native) {
        ren__free(w);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    native->bg = bgInitHidden(2, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    native->pixels = (unsigned short*)bgGetGfxPtr(native->bg);
    bgShow(native->bg);
    w->native_ctx = (void*)native;
    w->native_ready = (native->pixels != 0);
#endif
    return (Ren_Window*)w;
}

static void ren__nds_destroy(Ren_Window *win)
{
    Ren_NDSWindow *w = (Ren_NDSWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBNDS)
    Ren_NDSNative *native;
#endif
    if (!w) return;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBNDS)
    native = (Ren_NDSNative*)w->native_ctx;
    if (native) free(native);
#endif
    ren__free(w);
}

static void ren__nds_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_NDSWindow *w = (Ren_NDSWindow*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

static void *ren__nds_get_native_handle(Ren_Window *win)
{
    Ren_NDSWindow *w = (Ren_NDSWindow*)win;
    return w ? (w->native_ctx ? w->native_ctx : (void*)w) : 0;
}

static void ren__nds_present(Ren_Window *win)
{
    Ren_NDSWindow *w = (Ren_NDSWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBNDS)
    Ren_NDSNative *native;
#endif
    if (!w || !w->attached_view || !w->attached_view->pixels_bgra) return;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBNDS)
    native = (Ren_NDSNative*)w->native_ctx;
    if (w->native_ready && native && native->pixels) {
        swiWaitForVBlank();
        ren__wave4_blit_view_bgr555_opaque(native->pixels,
                                           REN__WAVE4_NDS_W,
                                           REN__WAVE4_NDS_H,
                                           REN__WAVE4_NDS_BG_W,
                                           w->attached_view);
    }
#endif
    w->present_count++;
}

static void *ren__nds_query_interface(Ren_Window *win, const char *iid)
{
    Ren_NDSWindow *w = (Ren_NDSWindow*)win;
    if (!w || !iid) return 0;
    if (strcmp(iid, REN_IID_SOFTFB_ATTACH) == 0)
        return (void*)&w->attach;
    if (strcmp(iid, REN_IID_PROFILE_NAME) == 0)
        return (void*)w->profile_name;
    return 0;
}

static const Ren_WindowVTable g_nds_vt = {
    ren__nds_create,
    ren__nds_destroy,
    ren__nds_get_client_size,
    ren__nds_get_native_handle,
    ren__nds_present,
    ren__nds_query_interface
};

const Ren_WindowVTable *rendimental_nds_window_vtable(void)
{
    return &g_nds_vt;
}

Ren_Result rendimental_register_nds_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_nds_vt);
}
