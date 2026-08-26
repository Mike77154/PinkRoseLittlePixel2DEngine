/* Canonical console presenter backend source. status: public-native | platform: gba | sdk: devkitPro / libgba */
#include "../../../../rendimental_internal.h"
#include "../../common/rend_console_wave4_pixels.h"

#include <string.h>

#if defined(RENDIMENTAL_CONSOLE_USE_LIBGBA)
#include <gba.h>
#endif

typedef struct Ren_GBAWindow {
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
} Ren_GBAWindow;

static void ren__gba_attach(void *user, const Ren_SoftFB_View *view)
{
    Ren_GBAWindow *w = (Ren_GBAWindow*)user;
    if (!w) return;
    w->attached_view = view;
}

static Ren_Window *ren__gba_create(const Ren_WindowDesc *desc)
{
    Ren_GBAWindow *w;
    int width = REN__WAVE4_GBA_W;
    int height = REN__WAVE4_GBA_H;
    if (desc) {
        if (desc->width > 0) width = desc->width;
        if (desc->height > 0) height = desc->height;
    }
    w = (Ren_GBAWindow*)ren__malloc(sizeof(*w));
    if (!w) return 0;
    memset(w, 0, sizeof(*w));
    w->width = width;
    w->height = height;
    w->native_width = REN__WAVE4_GBA_W;
    w->native_height = REN__WAVE4_GBA_H;
    w->profile_name = "GBA";
    w->attach.user = (void*)w;
    w->attach.attach = ren__gba_attach;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBGBA)
    irqInit();
    irqEnable(IRQ_VBLANK);
    REG_IME = 1;
    SetMode(MODE_3 | BG2_ON);
    w->native_ctx = (void*)VRAM;
    w->native_ready = 1;
#endif
    return (Ren_Window*)w;
}

static void ren__gba_destroy(Ren_Window *win)
{
    if (!win) return;
    ren__free(win);
}

static void ren__gba_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_GBAWindow *w = (Ren_GBAWindow*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

static void *ren__gba_get_native_handle(Ren_Window *win)
{
    Ren_GBAWindow *w = (Ren_GBAWindow*)win;
    return w ? (w->native_ctx ? w->native_ctx : (void*)w) : 0;
}

static void ren__gba_present(Ren_Window *win)
{
    Ren_GBAWindow *w = (Ren_GBAWindow*)win;
    if (!w || !w->attached_view || !w->attached_view->pixels_bgra) return;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBGBA)
    if (w->native_ready && w->native_ctx) {
        VBlankIntrWait();
        ren__wave4_blit_view_bgr555_opaque((unsigned short*)w->native_ctx,
                                           REN__WAVE4_GBA_W,
                                           REN__WAVE4_GBA_H,
                                           REN__WAVE4_GBA_W,
                                           w->attached_view);
    }
#endif
    w->present_count++;
}

static void *ren__gba_query_interface(Ren_Window *win, const char *iid)
{
    Ren_GBAWindow *w = (Ren_GBAWindow*)win;
    if (!w || !iid) return 0;
    if (strcmp(iid, REN_IID_SOFTFB_ATTACH) == 0)
        return (void*)&w->attach;
    if (strcmp(iid, REN_IID_PROFILE_NAME) == 0)
        return (void*)w->profile_name;
    return 0;
}

static const Ren_WindowVTable g_gba_vt = {
    ren__gba_create,
    ren__gba_destroy,
    ren__gba_get_client_size,
    ren__gba_get_native_handle,
    ren__gba_present,
    ren__gba_query_interface
};

const Ren_WindowVTable *rendimental_gba_window_vtable(void)
{
    return &g_gba_vt;
}

Ren_Result rendimental_register_gba_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_gba_vt);
}
