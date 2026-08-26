/* Canonical console backend source. status: public-native | platform: ps2 | sdk: PS2SDK + gsKit */
#include "../../gr_console_backends.h"
#if defined(GR_APIX_CONSOLE_USE_PS2SDK)
#include "../../common/gr_console_native_wave1_priv.h"
#endif

#include <string.h>
#include <stdlib.h>

#if defined(GR_APIX_CONSOLE_USE_PS2SDK)
#include <malloc.h>
#include <kernel.h>
#include <dmaKit.h>
#include <gsKit.h>

typedef struct GR_PS2Native {
    GSGLOBAL *gs;
    GSTEXTURE tex;
    unsigned short *upload_pixels;
} GR_PS2Native;
#endif

static void gr__ps2_submit(void *user, const GR_Command *cmd)
{
    GR_BackendSubmit submit;
    GR_PS2Target *target = (GR_PS2Target*)user;

    if (!target || !cmd) return;
    submit = gr_hosted_profile_backend_submit();
    if (!submit) return;
    submit((void*)&target->staged, cmd);
}

static void gr__fill_caps_ps2(GR_Caps *out_caps)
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

int gr_ps2_target_init(GR_PS2Target *target, gr_num width, gr_num height)
{
#if defined(GR_APIX_CONSOLE_USE_PS2SDK)
    GR_PS2Native *native;
    size_t bytes;
#endif
    if (!target) return 0;
    memset(target, 0, sizeof(*target));
    if (!gr_hosted_profile_target_init(&target->staged, width, height, 0, 0, "ps2"))
        return 0;

    target->native_width = 640;
    target->native_height = 448;

#if defined(GR_APIX_CONSOLE_USE_PS2SDK)
    native = (GR_PS2Native*)malloc(sizeof(*native));
    if (!native) {
        gr_hosted_profile_target_shutdown(&target->staged);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    bytes = (size_t)target->native_width * (size_t)target->native_height * sizeof(unsigned short);
    native->upload_pixels = (unsigned short*)memalign(128, bytes);
    if (!native->upload_pixels) {
        free(native);
        gr_hosted_profile_target_shutdown(&target->staged);
        return 0;
    }
    memset(native->upload_pixels, 0, bytes);

    native->gs = gsKit_init_global();
    if (!native->gs) {
        free(native->upload_pixels);
        free(native);
        gr_hosted_profile_target_shutdown(&target->staged);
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
    native->tex.Width = (unsigned int)target->native_width;
    native->tex.Height = (unsigned int)target->native_height;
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
        gr_hosted_profile_target_shutdown(&target->staged);
        return 0;
    }

    target->native_ctx = (void*)native;
    target->native_ready = 1;
#endif
    return 1;
}

void gr_ps2_target_shutdown(GR_PS2Target *target)
{
#if defined(GR_APIX_CONSOLE_USE_PS2SDK)
    GR_PS2Native *native;
#endif
    if (!target) return;
#if defined(GR_APIX_CONSOLE_USE_PS2SDK)
    native = (GR_PS2Native*)target->native_ctx;
    if (native) {
        if (native->gs) gsKit_deinit_global(native->gs);
        if (native->upload_pixels) free(native->upload_pixels);
        free(native);
    }
#endif
    gr_hosted_profile_target_shutdown(&target->staged);
    memset(target, 0, sizeof(*target));
}

gr_unum *gr_ps2_target_pixels(GR_PS2Target *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels(&target->staged);
}

const gr_unum *gr_ps2_target_pixels_const(const GR_PS2Target *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels_const(&target->staged);
}

int gr_ps2_target_present(GR_PS2Target *target)
{
    const gr_unum *src;
#if defined(GR_APIX_CONSOLE_USE_PS2SDK)
    GR_PS2Native *native;
#endif
    if (!target) return 0;
    src = gr_hosted_profile_target_pixels_const(&target->staged);
    if (!src) return 0;

#if defined(GR_APIX_CONSOLE_USE_PS2SDK)
    native = (GR_PS2Native*)target->native_ctx;
    if (target->native_ready && native && native->gs && native->upload_pixels) {
        gr__wave1_blit_scale_rgb565(native->upload_pixels,
                                    target->native_width,
                                    target->native_height,
                                    target->native_width,
                                    src,
                                    (int)target->staged.width,
                                    (int)target->staged.height,
                                    target->staged.stride_pixels);
        native->tex.Mem = (unsigned int*)native->upload_pixels;
        gsKit_texture_upload(native->gs, &native->tex);
        gsKit_clear(native->gs, GS_SETREG_RGBAQ(0x00, 0x00, 0x00, 0x00, 0x00));
        gsKit_prim_sprite_texture(native->gs, &native->tex,
                                  0.0f, 0.0f,
                                  0.0f, 0.0f,
                                  (float)target->native_width,
                                  (float)target->native_height,
                                  (float)target->native_width,
                                  (float)target->native_height,
                                  1,
                                  GS_SETREG_RGBAQ(0x80, 0x80, 0x80, 0x80, 0x00));
        gsKit_sync_flip(native->gs);
        gsKit_queue_exec(native->gs);
        gsKit_queue_reset(native->gs->Per_Queue);
    }
#endif

    target->present_count++;
    return gr_hosted_profile_target_present(&target->staged);
}

GR_BackendSubmit gr_backend_ps2(void)
{
    return gr__ps2_submit;
}

int gr_backend_ps2_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_ps2(out_caps);
    return 1;
}
