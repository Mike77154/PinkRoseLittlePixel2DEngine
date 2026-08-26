/* Canonical console presenter backend source. status: public-native | platform: ps2 | sdk: PS2SDK + gsKit */
#include "../../../../rendimental_internal.h"
#if defined(RENDIMENTAL_CONSOLE_USE_PS2SDK)
#include "../../common/rend_console_wave1_pixels.h"
#endif

#include <string.h>
#include <stdlib.h>

#if defined(RENDIMENTAL_CONSOLE_USE_PS2SDK)
#include <malloc.h>
#include <kernel.h>
#include <dmaKit.h>
#include <gsKit.h>

typedef struct Ren_PS2Native {
    GSGLOBAL *gs;
    GSTEXTURE tex;
    unsigned short *upload_pixels;
} Ren_PS2Native;
#endif

typedef struct Ren_PS2Window {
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
} Ren_PS2Window;

static void ren__ps2_attach(void *user, const Ren_SoftFB_View *view)
{
    Ren_PS2Window *w = (Ren_PS2Window*)user;
    if (!w) return;
    w->attached_view = view;
}

static Ren_Window *ren__ps2_create(const Ren_WindowDesc *desc)
{
    Ren_PS2Window *w;
    int width = 640;
    int height = 448;
#if defined(RENDIMENTAL_CONSOLE_USE_PS2SDK)
    Ren_PS2Native *native;
    size_t bytes;
#endif

    if (desc) {
        if (desc->width > 0) width = desc->width;
        if (desc->height > 0) height = desc->height;
    }

    w = (Ren_PS2Window*)ren__malloc(sizeof(Ren_PS2Window));
    if (!w) return 0;
    memset(w, 0, sizeof(*w));
    w->width = width;
    w->height = height;
    w->native_width = 640;
    w->native_height = 448;
    w->profile_name = "PS2";
    w->attach.user = (void*)w;
    w->attach.attach = ren__ps2_attach;

#if defined(RENDIMENTAL_CONSOLE_USE_PS2SDK)
    native = (Ren_PS2Native*)malloc(sizeof(*native));
    if (!native) {
        ren__free(w);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    bytes = (size_t)w->native_width * (size_t)w->native_height * sizeof(unsigned short);
    native->upload_pixels = (unsigned short*)memalign(128, bytes);
    if (!native->upload_pixels) {
        free(native);
        ren__free(w);
        return 0;
    }
    memset(native->upload_pixels, 0, bytes);

    native->gs = gsKit_init_global();
    if (!native->gs) {
        free(native->upload_pixels);
        free(native);
        ren__free(w);
        return 0;
    }
    native->gs->PSM = GS_PSM_CT16;
    native->gs->PSMZ = GS_PSMZ_16S;
    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC,
                D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);
    gsKit_init_screen(native->gs);
    gsKit_mode_switch(native->gs, GS_PERSISTENT);

    memset(&native->tex, 0, sizeof(native->tex));
    native->tex.Width = (unsigned int)w->native_width;
    native->tex.Height = (unsigned int)w->native_height;
    native->tex.PSM = GS_PSM_CT16;
    native->tex.Filter = GS_FILTER_NEAREST;
    native->tex.Delayed = 0;
    native->tex.Mem = (unsigned int*)native->upload_pixels;
    native->tex.Vram = gsKit_vram_alloc(native->gs,
                                        gsKit_texture_size(native->tex.Width, native->tex.Height, native->tex.PSM),
                                        GSKIT_ALLOC_USERBUFFER);
    if (native->tex.Vram == GSKIT_ALLOC_ERROR) {
        gsKit_deinit_global(native->gs);
        free(native->upload_pixels);
        free(native);
        ren__free(w);
        return 0;
    }
    w->native_ctx = (void*)native;
    w->native_ready = 1;
#endif
    return (Ren_Window*)w;
}

static void ren__ps2_destroy(Ren_Window *win)
{
    Ren_PS2Window *w = (Ren_PS2Window*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_PS2SDK)
    Ren_PS2Native *native;
#endif
    if (!w) return;
#if defined(RENDIMENTAL_CONSOLE_USE_PS2SDK)
    native = (Ren_PS2Native*)w->native_ctx;
    if (native) {
        if (native->gs) gsKit_deinit_global(native->gs);
        if (native->upload_pixels) free(native->upload_pixels);
        free(native);
    }
#endif
    ren__free(w);
}

static void ren__ps2_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_PS2Window *w = (Ren_PS2Window*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

static void *ren__ps2_get_native_handle(Ren_Window *win)
{
    Ren_PS2Window *w = (Ren_PS2Window*)win;
    return w ? (w->native_ctx ? w->native_ctx : (void*)w) : 0;
}

static void ren__ps2_present(Ren_Window *win)
{
    Ren_PS2Window *w = (Ren_PS2Window*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_PS2SDK)
    Ren_PS2Native *native;
#endif
    if (!w || !w->attached_view || !w->attached_view->pixels_bgra) return;

#if defined(RENDIMENTAL_CONSOLE_USE_PS2SDK)
    native = (Ren_PS2Native*)w->native_ctx;
    if (w->native_ready && native && native->gs && native->upload_pixels) {
        ren__wave1_blit_view_rgb565(native->upload_pixels,
                                    w->native_width,
                                    w->native_height,
                                    w->native_width,
                                    w->attached_view);
        native->tex.Mem = (unsigned int*)native->upload_pixels;
        gsKit_texture_upload(native->gs, &native->tex);
        gsKit_clear(native->gs, GS_SETREG_RGBAQ(0x00, 0x00, 0x00, 0x00, 0x00));
        gsKit_prim_sprite_texture(native->gs, &native->tex,
                                  0.0f, 0.0f,
                                  0.0f, 0.0f,
                                  (float)w->native_width,
                                  (float)w->native_height,
                                  (float)w->native_width,
                                  (float)w->native_height,
                                  1,
                                  GS_SETREG_RGBAQ(0x80, 0x80, 0x80, 0x80, 0x00));
        gsKit_sync_flip(native->gs);
        gsKit_queue_exec(native->gs);
        gsKit_queue_reset(native->gs->Per_Queue);
    }
#endif
    w->present_count++;
}

static void *ren__ps2_query_interface(Ren_Window *win, const char *iid)
{
    Ren_PS2Window *w = (Ren_PS2Window*)win;
    if (!w || !iid) return 0;
    if (strcmp(iid, REN_IID_SOFTFB_ATTACH) == 0)
        return (void*)&w->attach;
    if (strcmp(iid, REN_IID_PROFILE_NAME) == 0)
        return (void*)w->profile_name;
    return 0;
}

static const Ren_WindowVTable g_ps2_vt = {
    ren__ps2_create,
    ren__ps2_destroy,
    ren__ps2_get_client_size,
    ren__ps2_get_native_handle,
    ren__ps2_present,
    ren__ps2_query_interface
};

const Ren_WindowVTable *rendimental_ps2_window_vtable(void)
{
    return &g_ps2_vt;
}

Ren_Result rendimental_register_ps2_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_ps2_vt);
}
