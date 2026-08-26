/* Canonical console backend source. status: public-native | platform: nds | sdk: libnds / BlocksDS */
#include "../../gr_console_backends.h"
#include "../../common/gr_console_native_wave4_priv.h"

#include <string.h>
#include <stdlib.h>

#if defined(GR_APIX_CONSOLE_USE_LIBNDS)
#include <nds.h>

typedef struct GR_NDSNative {
    int bg;
    unsigned short *pixels;
} GR_NDSNative;
#endif

static void gr__fill_caps_nds(GR_Caps *out_caps)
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
    out_caps->max_tex_w = GR__WAVE4_NDS_W;
    out_caps->max_tex_h = GR__WAVE4_NDS_H;
}

int gr_nds_target_init(GR_NDSTarget *target, gr_num width, gr_num height)
{
#if defined(GR_APIX_CONSOLE_USE_LIBNDS)
    GR_NDSNative *native;
#endif
    if (!target) return 0;
    memset(target, 0, sizeof(*target));
    if (!gr_hosted_profile_target_init(&target->staged, width, height, 0, 0, "nds"))
        return 0;
    target->native_width = GR__WAVE4_NDS_W;
    target->native_height = GR__WAVE4_NDS_H;
#if defined(GR_APIX_CONSOLE_USE_LIBNDS)
    native = (GR_NDSNative*)malloc(sizeof(*native));
    if (!native) {
        gr_hosted_profile_target_shutdown(&target->staged);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    native->bg = bgInitHidden(2, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    native->pixels = (unsigned short*)bgGetGfxPtr(native->bg);
    bgShow(native->bg);
    target->native_ctx = (void*)native;
    target->native_ready = (native->pixels != 0);
#endif
    return 1;
}

void gr_nds_target_shutdown(GR_NDSTarget *target)
{
#if defined(GR_APIX_CONSOLE_USE_LIBNDS)
    GR_NDSNative *native;
#endif
    if (!target) return;
#if defined(GR_APIX_CONSOLE_USE_LIBNDS)
    native = (GR_NDSNative*)target->native_ctx;
    if (native) free(native);
#endif
    gr_hosted_profile_target_shutdown(&target->staged);
    memset(target, 0, sizeof(*target));
}

gr_unum *gr_nds_target_pixels(GR_NDSTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels(&target->staged);
}

const gr_unum *gr_nds_target_pixels_const(const GR_NDSTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels_const(&target->staged);
}

int gr_nds_target_present(GR_NDSTarget *target)
{
    const gr_unum *src;
    if (!target) return 0;
    src = gr_hosted_profile_target_pixels_const(&target->staged);
    if (!src) return 0;
#if defined(GR_APIX_CONSOLE_USE_LIBNDS)
    if (target->native_ready && target->native_ctx) {
        GR_NDSNative *native = (GR_NDSNative*)target->native_ctx;
        swiWaitForVBlank();
        gr__wave4_blit_rgb555_opaque(native->pixels,
                                     GR__WAVE4_NDS_W,
                                     GR__WAVE4_NDS_H,
                                     GR__WAVE4_NDS_BG_W,
                                     src,
                                     (int)target->staged.width,
                                     (int)target->staged.height,
                                     target->staged.stride_pixels);
    }
#endif
    target->present_count++;
    return gr_hosted_profile_target_present(&target->staged);
}

GR_BackendSubmit gr_backend_nds(void)
{
    return gr_hosted_profile_backend_submit();
}

int gr_backend_nds_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_nds(out_caps);
    return 1;
}
