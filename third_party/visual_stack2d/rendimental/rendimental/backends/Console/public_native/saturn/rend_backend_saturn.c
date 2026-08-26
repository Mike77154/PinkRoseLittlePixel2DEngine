/* Canonical console presenter backend source. status: public-native | platform: saturn | sdk: Yaul */
#include "../../../../rendimental_internal.h"
#include "../../common/rend_console_wave3_pixels.h"

#include <string.h>
#include <stdlib.h>

#if defined(RENDIMENTAL_CONSOLE_USE_YAUL)
#include <yaul.h>

typedef struct Ren_SaturnNative {
    volatile unsigned short *vram;
} Ren_SaturnNative;

static const vdp2_vram_cycp_t g_ren_saturn_vram_cycp = {
    {
        { VDP2_VRAM_CYCP_CHPNDR_NBG0, VDP2_VRAM_CYCP_CHPNDR_NBG0, VDP2_VRAM_CYCP_CHPNDR_NBG0, VDP2_VRAM_CYCP_CHPNDR_NBG0,
          VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS },
        { VDP2_VRAM_CYCP_CHPNDR_NBG0, VDP2_VRAM_CYCP_CHPNDR_NBG0, VDP2_VRAM_CYCP_CHPNDR_NBG0, VDP2_VRAM_CYCP_CHPNDR_NBG0,
          VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS },
        { VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS,
          VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS },
        { VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS,
          VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS, VDP2_VRAM_CYCP_NO_ACCESS }
    }
};
#endif

typedef struct Ren_SaturnWindow {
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
} Ren_SaturnWindow;

static void ren__saturn_attach(void *user, const Ren_SoftFB_View *view)
{
    Ren_SaturnWindow *w = (Ren_SaturnWindow*)user;
    if (!w) return;
    w->attached_view = view;
}

static Ren_Window *ren__saturn_create(const Ren_WindowDesc *desc)
{
    Ren_SaturnWindow *w;
    int width = REN__WAVE3_SATURN_W;
    int height = REN__WAVE3_SATURN_H;
#if defined(RENDIMENTAL_CONSOLE_USE_YAUL)
    Ren_SaturnNative *native;
    const vdp2_scrn_bitmap_format_t format = {
        VDP2_SCRN_NBG0,
        VDP2_SCRN_CCC_RGB_32768,
        VDP2_SCRN_BITMAP_SIZE_512X256,
        0x00000000,
        VDP2_VRAM_ADDR(0, 0x00000)
    };
#endif
    if (desc) {
        if (desc->width > 0) width = desc->width;
        if (desc->height > 0) height = desc->height;
    }
    w = (Ren_SaturnWindow*)ren__malloc(sizeof(*w));
    if (!w) return 0;
    memset(w, 0, sizeof(*w));
    w->width = width;
    w->height = height;
    w->native_width = REN__WAVE3_SATURN_W;
    w->native_height = REN__WAVE3_SATURN_H;
    w->profile_name = "Saturn";
    w->attach.user = (void*)w;
    w->attach.attach = ren__saturn_attach;
#if defined(RENDIMENTAL_CONSOLE_USE_YAUL)
    native = (Ren_SaturnNative*)malloc(sizeof(*native));
    if (!native) {
        ren__free(w);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    native->vram = (volatile unsigned short*)VDP2_VRAM_ADDR(0, 0x00000);

    vdp2_scrn_bitmap_format_set(&format);
    vdp2_scrn_priority_set(VDP2_SCRN_NBG0, 7);
    vdp2_scrn_display_set(VDP2_SCRN_DISP_NBG0);
    vdp2_vram_cycp_set(&g_ren_saturn_vram_cycp);
    vdp2_scrn_back_color_set(VDP2_VRAM_ADDR(3, 0x01FFFE), RGB1555(1, 0, 0, 0));
    vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE,
                              VDP2_TVMD_HORZ_NORMAL_A,
                              VDP2_TVMD_VERT_240);
    vdp2_tvmd_display_set();
    vdp2_sync();
    vdp2_sync_wait();

    w->native_ctx = (void*)native;
    w->native_ready = 1;
#endif
    return (Ren_Window*)w;
}

static void ren__saturn_destroy(Ren_Window *win)
{
    Ren_SaturnWindow *w = (Ren_SaturnWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_YAUL)
    Ren_SaturnNative *native;
#endif
    if (!w) return;
#if defined(RENDIMENTAL_CONSOLE_USE_YAUL)
    native = (Ren_SaturnNative*)w->native_ctx;
    if (native) free(native);
#endif
    ren__free(w);
}

static void ren__saturn_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_SaturnWindow *w = (Ren_SaturnWindow*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

static void *ren__saturn_get_native_handle(Ren_Window *win)
{
    Ren_SaturnWindow *w = (Ren_SaturnWindow*)win;
    return w ? (w->native_ctx ? w->native_ctx : (void*)w) : 0;
}

static void ren__saturn_present(Ren_Window *win)
{
    Ren_SaturnWindow *w = (Ren_SaturnWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_YAUL)
    Ren_SaturnNative *native;
    int y;
#endif
    if (!w || !w->attached_view || !w->attached_view->pixels_bgra) return;
#if defined(RENDIMENTAL_CONSOLE_USE_YAUL)
    native = (Ren_SaturnNative*)w->native_ctx;
    if (w->native_ready && native && native->vram) {
        for (y = 0; y < 256; ++y) {
            memset((void*)(native->vram + (long)y * (long)REN__WAVE3_SATURN_STRIDE),
                   0,
                   (size_t)REN__WAVE3_SATURN_STRIDE * sizeof(unsigned short));
        }
        ren__wave3_blit_view_saturn1555((unsigned short*)native->vram,
                                        REN__WAVE3_SATURN_W,
                                        REN__WAVE3_SATURN_H,
                                        REN__WAVE3_SATURN_STRIDE,
                                        w->attached_view);
        vdp2_sync();
        vdp2_sync_wait();
    }
#endif
    w->present_count++;
}

static void *ren__saturn_query_interface(Ren_Window *win, const char *iid)
{
    Ren_SaturnWindow *w = (Ren_SaturnWindow*)win;
    if (!w || !iid) return 0;
    if (strcmp(iid, REN_IID_SOFTFB_ATTACH) == 0)
        return (void*)&w->attach;
    if (strcmp(iid, REN_IID_PROFILE_NAME) == 0)
        return (void*)w->profile_name;
    return 0;
}

static const Ren_WindowVTable g_saturn_vt = {
    ren__saturn_create,
    ren__saturn_destroy,
    ren__saturn_get_client_size,
    ren__saturn_get_native_handle,
    ren__saturn_present,
    ren__saturn_query_interface
};

const Ren_WindowVTable *rendimental_saturn_window_vtable(void)
{
    return &g_saturn_vt;
}

Ren_Result rendimental_register_saturn_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_saturn_vt);
}
