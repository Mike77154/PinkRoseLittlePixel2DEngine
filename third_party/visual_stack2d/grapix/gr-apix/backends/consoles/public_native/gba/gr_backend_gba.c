/* Canonical console backend source. status: public-native | platform: gba | sdk: devkitPro / libgba */
#include "../../gr_console_backends.h"
#include "../../common/gr_console_native_wave4_priv.h"

#include <string.h>

#if defined(GR_APIX_CONSOLE_USE_LIBGBA)
#include <gba.h>
#endif

static void gr__fill_caps_gba(GR_Caps *out_caps)
{
    if (!out_caps) return;
    gr_caps_make_framebuffer(out_caps);
    out_caps->has_tiles = 1;
    out_caps->has_oam_sprites = 1;
    out_caps->max_sprites = 128;
    out_caps->max_colors = 32768;
    out_caps->supports_rotate = 1;
    out_caps->supports_scale = 1;
    out_caps->supports_affine = 1;
    out_caps->max_tex_w = GR__WAVE4_GBA_W;
    out_caps->max_tex_h = GR__WAVE4_GBA_H;
}

int gr_gba_target_init(GR_GBATarget *target, gr_num width, gr_num height)
{
    if (!target) return 0;
    memset(target, 0, sizeof(*target));
    if (!gr_hosted_profile_target_init(&target->staged, width, height, 0, 0, "gba"))
        return 0;
    target->native_width = GR__WAVE4_GBA_W;
    target->native_height = GR__WAVE4_GBA_H;
#if defined(GR_APIX_CONSOLE_USE_LIBGBA)
    irqInit();
    irqEnable(IRQ_VBLANK);
    REG_IME = 1;
    SetMode(MODE_3 | BG2_ON);
    target->native_ctx = (void*)VRAM;
    target->native_ready = 1;
#endif
    return 1;
}

void gr_gba_target_shutdown(GR_GBATarget *target)
{
    if (!target) return;
    gr_hosted_profile_target_shutdown(&target->staged);
    memset(target, 0, sizeof(*target));
}

gr_unum *gr_gba_target_pixels(GR_GBATarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels(&target->staged);
}

const gr_unum *gr_gba_target_pixels_const(const GR_GBATarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels_const(&target->staged);
}

int gr_gba_target_present(GR_GBATarget *target)
{
    const gr_unum *src;
    if (!target) return 0;
    src = gr_hosted_profile_target_pixels_const(&target->staged);
    if (!src) return 0;
#if defined(GR_APIX_CONSOLE_USE_LIBGBA)
    if (target->native_ready && target->native_ctx) {
        VBlankIntrWait();
        gr__wave4_blit_rgb555_opaque((unsigned short*)target->native_ctx,
                                     GR__WAVE4_GBA_W,
                                     GR__WAVE4_GBA_H,
                                     GR__WAVE4_GBA_W,
                                     src,
                                     (int)target->staged.width,
                                     (int)target->staged.height,
                                     target->staged.stride_pixels);
    }
#endif
    target->present_count++;
    return gr_hosted_profile_target_present(&target->staged);
}

GR_BackendSubmit gr_backend_gba(void)
{
    return gr_hosted_profile_backend_submit();
}

int gr_backend_gba_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_gba(out_caps);
    return 1;
}
