/* Canonical console presenter backend source. status: public-native | platform: gamecube | sdk: libogc */
#include "../../../../rendimental_internal.h"
#if defined(RENDIMENTAL_CONSOLE_USE_LIBOGC)
#include "../../common/rend_console_wave2_libogc.h"
#endif

#include <string.h>
#include <stdlib.h>

#if defined(RENDIMENTAL_CONSOLE_USE_LIBOGC)
#include <malloc.h>
#include <gccore.h>

typedef struct Ren_LibOGCNative {
    GXRModeObj *rmode;
    void *framebuffers[2];
    int fb_index;
    void *gp_fifo;
    unsigned short *texture_pixels;
    int texture_width;
    int texture_height;
    GXTexObj texobj;
} Ren_LibOGCNative;

static int ren__libogc_init_video(Ren_LibOGCNative *native, int *out_w, int *out_h)
{
    GXColor bg;
    f32 yscale;
    u32 xfbHeight;
    Mtx44 proj;
    size_t tex_bytes;

    if (!native || !out_w || !out_h) return 0;
    VIDEO_Init();
    native->rmode = VIDEO_GetPreferredMode(0);
    if (!native->rmode) return 0;
    native->framebuffers[0] = MEM_K0_TO_K1(SYS_AllocateFramebuffer(native->rmode));
    native->framebuffers[1] = MEM_K0_TO_K1(SYS_AllocateFramebuffer(native->rmode));
    if (!native->framebuffers[0] || !native->framebuffers[1]) return 0;

    *out_w = (int)native->rmode->fbWidth;
    *out_h = (int)native->rmode->xfbHeight;
    native->texture_width = ren__wave2_next_pow2(*out_w);
    native->texture_height = ren__wave2_next_pow2(*out_h);
    native->gp_fifo = memalign(32, 256 * 1024);
    if (!native->gp_fifo) return 0;
    memset(native->gp_fifo, 0, 256 * 1024);
    tex_bytes = (size_t)native->texture_width * (size_t)native->texture_height * sizeof(unsigned short);
    native->texture_pixels = (unsigned short*)memalign(32, tex_bytes);
    if (!native->texture_pixels) return 0;
    memset(native->texture_pixels, 0, tex_bytes);

    VIDEO_Configure(native->rmode);
    VIDEO_SetNextFramebuffer(native->framebuffers[0]);
    VIDEO_SetBlack(0);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    if (native->rmode->viTVMode & VI_NON_INTERLACE)
        VIDEO_WaitVSync();

    GX_Init(native->gp_fifo, 256 * 1024);
    bg.r = 0;
    bg.g = 0;
    bg.b = 0;
    bg.a = 0xFF;
    GX_SetCopyClear(bg, 0x00ffffff);
    GX_SetViewport(0, 0, native->rmode->fbWidth, native->rmode->efbHeight, 0, 1);
    yscale = GX_GetYScaleFactor(native->rmode->efbHeight, native->rmode->xfbHeight);
    xfbHeight = GX_SetDispCopyYScale(yscale);
    GX_SetScissor(0, 0, native->rmode->fbWidth, native->rmode->efbHeight);
    GX_SetDispCopySrc(0, 0, native->rmode->fbWidth, native->rmode->efbHeight);
    GX_SetDispCopyDst(native->rmode->fbWidth, xfbHeight);
    GX_SetCopyFilter(native->rmode->aa, native->rmode->sample_pattern, GX_TRUE, native->rmode->vfilter);
    GX_SetFieldMode(native->rmode->field_rendering,
                    ((native->rmode->viHeight == 2 * native->rmode->xfbHeight) ? GX_ENABLE : GX_DISABLE));
    GX_SetCullMode(GX_CULL_NONE);
    GX_SetZMode(GX_DISABLE, GX_ALWAYS, GX_FALSE);
    GX_SetColorUpdate(GX_TRUE);
    GX_SetAlphaUpdate(GX_TRUE);
    GX_CopyDisp(native->framebuffers[0], GX_TRUE);
    GX_SetDispCopyGamma(GX_GM_1_0);
    GX_ClearVtxDesc();
    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GX_SetNumChans(1);
    GX_SetNumTexGens(1);
    GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GX_SetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    guOrtho(proj, 0.0f, (f32)(*out_h), 0.0f, (f32)(*out_w), 0.0f, 1.0f);
    GX_SetProjection(proj, GX_ORTHOGRAPHIC);
    GX_InitTexObj(&native->texobj,
                  native->texture_pixels,
                  native->texture_width,
                  native->texture_height,
                  GX_TF_RGB565,
                  GX_CLAMP,
                  GX_CLAMP,
                  GX_FALSE);
    GX_InitTexObjLOD(&native->texobj,
                     GX_NEAR,
                     GX_NEAR,
                     0.0f,
                     0.0f,
                     0.0f,
                     GX_FALSE,
                     GX_FALSE,
                     GX_ANISO_1);
    DCFlushRange(native->texture_pixels, tex_bytes);
    GX_InvalidateTexAll();
    return 1;
}

static void ren__libogc_shutdown_video(Ren_LibOGCNative *native)
{
    if (!native) return;
    if (native->texture_pixels) free(native->texture_pixels);
    if (native->gp_fifo) free(native->gp_fifo);
}

static void ren__libogc_present_native(Ren_LibOGCNative *native, int native_w, int native_h, const Ren_SoftFB_View *view)
{
    float u2;
    float v2;
    size_t tex_bytes;
    if (!native || !view || !view->pixels_bgra || !native->texture_pixels) return;
    tex_bytes = (size_t)native->texture_width * (size_t)native->texture_height * sizeof(unsigned short);
    memset(native->texture_pixels, 0, tex_bytes);
    ren__wave1_blit_view_rgb565(native->texture_pixels,
                                native_w,
                                native_h,
                                native->texture_width,
                                view);
    DCFlushRange(native->texture_pixels, tex_bytes);
    GX_InvalidateTexAll();
    GX_LoadTexObj(&native->texobj, GX_TEXMAP0);
    u2 = (float)native_w / (float)native->texture_width;
    v2 = (float)native_h / (float)native->texture_height;
    GX_Begin(GX_QUADS, GX_VTXFMT0, 4);
    GX_Position3f32(0.0f, 0.0f, 0.0f);
    GX_TexCoord2f32(0.0f, 0.0f);
    GX_Position3f32((f32)native_w, 0.0f, 0.0f);
    GX_TexCoord2f32(u2, 0.0f);
    GX_Position3f32((f32)native_w, (f32)native_h, 0.0f);
    GX_TexCoord2f32(u2, v2);
    GX_Position3f32(0.0f, (f32)native_h, 0.0f);
    GX_TexCoord2f32(0.0f, v2);
    GX_End();
    GX_DrawDone();
    GX_CopyDisp(native->framebuffers[native->fb_index], GX_TRUE);
    VIDEO_SetNextFramebuffer(native->framebuffers[native->fb_index]);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    native->fb_index ^= 1;
}
#endif

typedef struct Ren_GameCubeWindow {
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
} Ren_GameCubeWindow;

static void ren__gamecube_attach(void *user, const Ren_SoftFB_View *view)
{
    Ren_GameCubeWindow *w = (Ren_GameCubeWindow*)user;
    if (!w) return;
    w->attached_view = view;
}

static Ren_Window *ren__gamecube_create(const Ren_WindowDesc *desc)
{
    Ren_GameCubeWindow *w;
    int width = 640;
    int height = 480;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBOGC)
    Ren_LibOGCNative *native;
#endif
    if (desc) {
        if (desc->width > 0) width = desc->width;
        if (desc->height > 0) height = desc->height;
    }
    w = (Ren_GameCubeWindow*)ren__malloc(sizeof(Ren_GameCubeWindow));
    if (!w) return 0;
    memset(w, 0, sizeof(*w));
    w->width = width;
    w->height = height;
    w->native_width = 640;
    w->native_height = 480;
    w->profile_name = "GameCube";
    w->attach.user = (void*)w;
    w->attach.attach = ren__gamecube_attach;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBOGC)
    native = (Ren_LibOGCNative*)malloc(sizeof(*native));
    if (!native) {
        ren__free(w);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    if (!ren__libogc_init_video(native, &w->native_width, &w->native_height)) {
        ren__libogc_shutdown_video(native);
        free(native);
        ren__free(w);
        return 0;
    }
    w->native_ctx = (void*)native;
    w->native_ready = 1;
#endif
    return (Ren_Window*)w;
}

static void ren__gamecube_destroy(Ren_Window *win)
{
    Ren_GameCubeWindow *w = (Ren_GameCubeWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBOGC)
    Ren_LibOGCNative *native;
#endif
    if (!w) return;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBOGC)
    native = (Ren_LibOGCNative*)w->native_ctx;
    if (native) {
        ren__libogc_shutdown_video(native);
        free(native);
    }
#endif
    ren__free(w);
}

static void ren__gamecube_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_GameCubeWindow *w = (Ren_GameCubeWindow*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

static void *ren__gamecube_get_native_handle(Ren_Window *win)
{
    Ren_GameCubeWindow *w = (Ren_GameCubeWindow*)win;
    return w ? (w->native_ctx ? w->native_ctx : (void*)w) : 0;
}

static void ren__gamecube_present(Ren_Window *win)
{
    Ren_GameCubeWindow *w = (Ren_GameCubeWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBOGC)
    Ren_LibOGCNative *native;
#endif
    if (!w || !w->attached_view || !w->attached_view->pixels_bgra) return;
#if defined(RENDIMENTAL_CONSOLE_USE_LIBOGC)
    native = (Ren_LibOGCNative*)w->native_ctx;
    if (w->native_ready && native)
        ren__libogc_present_native(native, w->native_width, w->native_height, w->attached_view);
#endif
    w->present_count++;
}

static void *ren__gamecube_query_interface(Ren_Window *win, const char *iid)
{
    Ren_GameCubeWindow *w = (Ren_GameCubeWindow*)win;
    if (!w || !iid) return 0;
    if (strcmp(iid, REN_IID_SOFTFB_ATTACH) == 0)
        return (void*)&w->attach;
    if (strcmp(iid, REN_IID_PROFILE_NAME) == 0)
        return (void*)w->profile_name;
    return 0;
}

static const Ren_WindowVTable g_gamecube_vt = {
    ren__gamecube_create,
    ren__gamecube_destroy,
    ren__gamecube_get_client_size,
    ren__gamecube_get_native_handle,
    ren__gamecube_present,
    ren__gamecube_query_interface
};

const Ren_WindowVTable *rendimental_gamecube_window_vtable(void)
{
    return &g_gamecube_vt;
}

Ren_Result rendimental_register_gamecube_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_gamecube_vt);
}
