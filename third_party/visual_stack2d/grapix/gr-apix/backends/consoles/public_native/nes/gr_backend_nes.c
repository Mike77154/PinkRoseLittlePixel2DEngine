/* Canonical console backend source. status: public-native | platform: nes | sdk: GBDK-2020 */
#include "../../gr_console_backends.h"
#include "../../common/gr_console_native_wave4_priv.h"

#include <string.h>
#include <stdlib.h>

#if defined(GR_APIX_CONSOLE_USE_GBDK)
#include <gbdk/platform.h>

typedef struct GR_NESNative {
    unsigned char chr[GR__WAVE4_GBDK_CHR_BYTES];
    unsigned char map[GR__WAVE4_NES_MAP_BYTES];
    unsigned char attrs[GR__WAVE4_NES_MAP_BYTES];
} GR_NESNative;
#endif

static void gr__fill_caps_nes(GR_Caps *out_caps)
{
    if (!out_caps) return;
    gr_caps_make_tile_ppu(out_caps);
    out_caps->max_sprites = 64;
    out_caps->max_sprites_per_scanline = 8;
    out_caps->max_colors = 64;
    out_caps->tile_w = 8;
    out_caps->tile_h = 8;
    out_caps->max_tex_w = GR__WAVE4_NES_W;
    out_caps->max_tex_h = GR__WAVE4_NES_H;
    out_caps->vram_upload_budget_bytes_per_frame = GR__WAVE4_GBDK_CHR_BYTES + GR__WAVE4_NES_MAP_BYTES;
}

int gr_nes_target_init(GR_NESTarget *target, gr_num width, gr_num height)
{
#if defined(GR_APIX_CONSOLE_USE_GBDK)
    GR_NESNative *native;
#endif
    if (!target) return 0;
    memset(target, 0, sizeof(*target));
    if (!gr_hosted_profile_target_init(&target->staged, width, height, 0, 0, "nes"))
        return 0;
    target->native_width = GR__WAVE4_NES_W;
    target->native_height = GR__WAVE4_NES_H;
#if defined(GR_APIX_CONSOLE_USE_GBDK)
    native = (GR_NESNative*)malloc(sizeof(*native));
    if (!native) {
        gr_hosted_profile_target_shutdown(&target->staged);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    memset(native->attrs, 0, sizeof(native->attrs));
    display_off();
    SHOW_BKG;
    DISPLAY_ON;
    target->native_ctx = (void*)native;
    target->native_ready = 1;
#endif
    return 1;
}

void gr_nes_target_shutdown(GR_NESTarget *target)
{
#if defined(GR_APIX_CONSOLE_USE_GBDK)
    GR_NESNative *native;
#endif
    if (!target) return;
#if defined(GR_APIX_CONSOLE_USE_GBDK)
    native = (GR_NESNative*)target->native_ctx;
    if (native) free(native);
#endif
    gr_hosted_profile_target_shutdown(&target->staged);
    memset(target, 0, sizeof(*target));
}

gr_unum *gr_nes_target_pixels(GR_NESTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels(&target->staged);
}

const gr_unum *gr_nes_target_pixels_const(const GR_NESTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels_const(&target->staged);
}

int gr_nes_target_present(GR_NESTarget *target)
{
    const gr_unum *src;
    if (!target) return 0;
    src = gr_hosted_profile_target_pixels_const(&target->staged);
    if (!src) return 0;
#if defined(GR_APIX_CONSOLE_USE_GBDK)
    if (target->native_ready && target->native_ctx) {
        GR_NESNative *native = (GR_NESNative*)target->native_ctx;
        int unique_tiles = 0;
        gr__wave4_pack_gbdk_tiles_from_abgr(native->chr,
                                            GR__WAVE4_GBDK_MAX_TILES,
                                            native->map,
                                            GR__WAVE4_NES_MAP_W,
                                            GR__WAVE4_NES_MAP_H,
                                            src,
                                            (int)target->staged.width,
                                            (int)target->staged.height,
                                            target->staged.stride_pixels,
                                            &unique_tiles);
        vsync();
        set_bkg_data(0u, (unsigned char)unique_tiles, native->chr);
        set_bkg_tiles(0u, 0u, GR__WAVE4_NES_MAP_W, GR__WAVE4_NES_MAP_H, native->map);
        set_bkg_attributes(0u, 0u, GR__WAVE4_NES_MAP_W, GR__WAVE4_NES_MAP_H, native->attrs);
        SHOW_BKG;
    }
#endif
    target->present_count++;
    return gr_hosted_profile_target_present(&target->staged);
}

GR_BackendSubmit gr_backend_nes(void)
{
    return gr_hosted_profile_backend_submit();
}

int gr_backend_nes_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_nes(out_caps);
    return 1;
}
