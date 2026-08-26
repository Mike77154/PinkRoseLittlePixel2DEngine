/* Canonical console backend source. status: public-native | platform: gamecube | sdk: libogc */
#include "../../gr_console_backends.h"
#if defined(GR_APIX_CONSOLE_USE_LIBOGC)
#include "../../common/gr_console_native_wave2_libogc.h"
#endif

#include <string.h>
#include <stdlib.h>

#if defined(GR_APIX_CONSOLE_USE_LIBOGC)
#include <malloc.h>
#include <gccore.h>

typedef struct GR_LibOGCNative {
    GXRModeObj *rmode;
    void *framebuffers[2];
    int fb_index;
    void *gp_fifo;
    unsigned short *texture_pixels;
    int texture_width;
    int texture_height;
    GXTexObj texobj;
} GR_LibOGCNative;

static int gr__libogc_init_video(GR_LibOGCNative *native, int *out_w, int *out_h)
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
    native->texture_width = gr__wave2_next_pow2(*out_w);
    native->texture_height = gr__wave2_next_pow2(*out_h);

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

static void gr__libogc_shutdown_video(GR_LibOGCNative *native)
{
    if (!native) return;
    if (native->texture_pixels) free(native->texture_pixels);
    if (native->gp_fifo) free(native->gp_fifo);
}

static void gr__libogc_present(GR_LibOGCNative *native, int native_w, int native_h, const gr_unum *src, int src_w, int src_h, int src_stride)
{
    float u2;
    float v2;
    size_t tex_bytes;
    if (!native || !src || !native->texture_pixels) return;
    tex_bytes = (size_t)native->texture_width * (size_t)native->texture_height * sizeof(unsigned short);
    memset(native->texture_pixels, 0, tex_bytes);
    gr__wave1_blit_scale_rgb565(native->texture_pixels,
                                native_w,
                                native_h,
                                native->texture_width,
                                src,
                                src_w,
                                src_h,
                                src_stride);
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

static void gr__gamecube_submit(void *user, const GR_Command *cmd)
{
    GR_BackendSubmit submit;
    GR_GameCubeTarget *target = (GR_GameCubeTarget*)user;
    if (!target || !cmd) return;
    submit = gr_hosted_profile_backend_submit();
    if (!submit) return;
    submit((void*)&target->staged, cmd);
}

static void gr__fill_caps_gamecube(GR_Caps *out_caps)
{
    if (!out_caps) return;
    gr_caps_make_framebuffer(out_caps);
    out_caps->supports_alpha = 1;
    out_caps->supports_additive = 1;
    out_caps->supports_scissor = 1;
    out_caps->supports_rotate = 1;
    out_caps->supports_scale = 1;
    out_caps->supports_affine = 1;
    out_caps->max_tex_w = 1024;
    out_caps->max_tex_h = 1024;
}

int gr_gamecube_target_init(GR_GameCubeTarget *target, gr_num width, gr_num height)
{
#if defined(GR_APIX_CONSOLE_USE_LIBOGC)
    GR_LibOGCNative *native;
#endif
    if (!target) return 0;
    memset(target, 0, sizeof(*target));
    if (!gr_hosted_profile_target_init(&target->staged, width, height, 0, 0, "gamecube"))
        return 0;
    target->native_width = 640;
    target->native_height = 480;
#if defined(GR_APIX_CONSOLE_USE_LIBOGC)
    native = (GR_LibOGCNative*)malloc(sizeof(*native));
    if (!native) {
        gr_hosted_profile_target_shutdown(&target->staged);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    if (!gr__libogc_init_video(native, &target->native_width, &target->native_height)) {
        gr__libogc_shutdown_video(native);
        free(native);
        gr_hosted_profile_target_shutdown(&target->staged);
        return 0;
    }
    target->native_ctx = (void*)native;
    target->native_ready = 1;
#endif
    return 1;
}

void gr_gamecube_target_shutdown(GR_GameCubeTarget *target)
{
#if defined(GR_APIX_CONSOLE_USE_LIBOGC)
    GR_LibOGCNative *native;
#endif
    if (!target) return;
#if defined(GR_APIX_CONSOLE_USE_LIBOGC)
    native = (GR_LibOGCNative*)target->native_ctx;
    if (native) {
        gr__libogc_shutdown_video(native);
        free(native);
    }
#endif
    gr_hosted_profile_target_shutdown(&target->staged);
    memset(target, 0, sizeof(*target));
}

gr_unum *gr_gamecube_target_pixels(GR_GameCubeTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels(&target->staged);
}

const gr_unum *gr_gamecube_target_pixels_const(const GR_GameCubeTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels_const(&target->staged);
}

int gr_gamecube_target_present(GR_GameCubeTarget *target)
{
    const gr_unum *src;
#if defined(GR_APIX_CONSOLE_USE_LIBOGC)
    GR_LibOGCNative *native;
#endif
    if (!target) return 0;
    src = gr_hosted_profile_target_pixels_const(&target->staged);
    if (!src) return 0;
#if defined(GR_APIX_CONSOLE_USE_LIBOGC)
    native = (GR_LibOGCNative*)target->native_ctx;
    if (target->native_ready && native)
        gr__libogc_present(native,
                           target->native_width,
                           target->native_height,
                           src,
                           (int)target->staged.width,
                           (int)target->staged.height,
                           target->staged.stride_pixels);
#endif
    target->present_count++;
    return gr_hosted_profile_target_present(&target->staged);
}

GR_BackendSubmit gr_backend_gamecube(void)
{
    return gr__gamecube_submit;
}

int gr_backend_gamecube_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_gamecube(out_caps);
    return 1;
}
