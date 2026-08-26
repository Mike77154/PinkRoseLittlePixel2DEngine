/* Canonical console backend source. status: public-native | platform: snes | sdk: PVSnesLib */
#include "../../gr_console_backends.h"
#include "../../common/gr_console_native_wave3_priv.h"

#include <string.h>
#include <stdlib.h>

#if defined(GR_APIX_CONSOLE_USE_PVSNESLIB)
#include <snes.h>

typedef struct GR_SNESNative {
    unsigned char *indexed_frame;
    unsigned char *tile_bytes;
    unsigned short *tilemap;
    unsigned short palette[256];
} GR_SNESNative;
#endif

static void gr__fill_caps_snes(GR_Caps *out_caps)
{
    if (!out_caps) return;
    gr_caps_make_framebuffer(out_caps);
    out_caps->has_tiles = 1;
    out_caps->has_oam_sprites = 1;
    out_caps->max_colors = 256;
    out_caps->max_tex_w = GR__WAVE3_SNES_W;
    out_caps->max_tex_h = GR__WAVE3_SNES_H;
    out_caps->vram_upload_budget_bytes_per_frame = GR__WAVE3_SNES_GFX_BYTES + GR__WAVE3_SNES_MAP_BYTES + 512;
}

int gr_snes_target_init(GR_SNESTarget *target, gr_num width, gr_num height)
{
#if defined(GR_APIX_CONSOLE_USE_PVSNESLIB)
    GR_SNESNative *native;
#endif
    if (!target) return 0;
    memset(target, 0, sizeof(*target));
    if (!gr_hosted_profile_target_init(&target->staged, width, height, 0, 0, "snes"))
        return 0;

    target->native_width = GR__WAVE3_SNES_W;
    target->native_height = GR__WAVE3_SNES_H;

#if defined(GR_APIX_CONSOLE_USE_PVSNESLIB)
    native = (GR_SNESNative*)malloc(sizeof(*native));
    if (!native) {
        gr_hosted_profile_target_shutdown(&target->staged);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    native->indexed_frame = (unsigned char*)malloc((size_t)GR__WAVE3_SNES_W * (size_t)GR__WAVE3_SNES_H);
    native->tile_bytes = (unsigned char*)malloc((size_t)GR__WAVE3_SNES_GFX_BYTES);
    native->tilemap = (unsigned short*)malloc((size_t)GR__WAVE3_SNES_MAP_BYTES);
    if (!native->indexed_frame || !native->tile_bytes || !native->tilemap) {
        if (native->indexed_frame) free(native->indexed_frame);
        if (native->tile_bytes) free(native->tile_bytes);
        if (native->tilemap) free(native->tilemap);
        free(native);
        gr_hosted_profile_target_shutdown(&target->staged);
        return 0;
    }
    memset(native->indexed_frame, 0, (size_t)GR__WAVE3_SNES_W * (size_t)GR__WAVE3_SNES_H);
    memset(native->tile_bytes, 0, (size_t)GR__WAVE3_SNES_GFX_BYTES);
    memset(native->tilemap, 0, (size_t)GR__WAVE3_SNES_MAP_BYTES);
    gr__wave3_build_snes_palette(native->palette);

    setMode(BG_MODE3, 0);
    bgSetDisable(1);
    bgSetDisable(2);
    bgSetMapPtr(0, 0x0000, SC_32x32);
    bgSetGfxPtr(0, 0x1000);
    WaitForVBlank();
    dmaCopyCGram((unsigned char*)native->palette, 0, 256 * 2);
    setScreenOn();

    target->native_ctx = (void*)native;
    target->native_ready = 1;
#endif
    return 1;
}

void gr_snes_target_shutdown(GR_SNESTarget *target)
{
#if defined(GR_APIX_CONSOLE_USE_PVSNESLIB)
    GR_SNESNative *native;
#endif
    if (!target) return;
#if defined(GR_APIX_CONSOLE_USE_PVSNESLIB)
    native = (GR_SNESNative*)target->native_ctx;
    if (native) {
        if (native->indexed_frame) free(native->indexed_frame);
        if (native->tile_bytes) free(native->tile_bytes);
        if (native->tilemap) free(native->tilemap);
        free(native);
    }
#endif
    gr_hosted_profile_target_shutdown(&target->staged);
    memset(target, 0, sizeof(*target));
}

gr_unum *gr_snes_target_pixels(GR_SNESTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels(&target->staged);
}

const gr_unum *gr_snes_target_pixels_const(const GR_SNESTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels_const(&target->staged);
}

int gr_snes_target_present(GR_SNESTarget *target)
{
    const gr_unum *src;
#if defined(GR_APIX_CONSOLE_USE_PVSNESLIB)
    GR_SNESNative *native;
#endif
    if (!target) return 0;
    src = gr_hosted_profile_target_pixels_const(&target->staged);
    if (!src) return 0;

#if defined(GR_APIX_CONSOLE_USE_PVSNESLIB)
    native = (GR_SNESNative*)target->native_ctx;
    if (target->native_ready && native) {
        gr__wave3_scale_to_index332(native->indexed_frame,
                                    GR__WAVE3_SNES_W,
                                    GR__WAVE3_SNES_H,
                                    src,
                                    (int)target->staged.width,
                                    (int)target->staged.height,
                                    target->staged.stride_pixels);
        gr__wave3_pack_snes_tiles(native->tile_bytes, native->tilemap, native->indexed_frame);
        WaitForVBlank();
        dmaCopyCGram((unsigned char*)native->palette, 0, 256 * 2);
        dmaCopyVram(native->tile_bytes, 0x1000, GR__WAVE3_SNES_GFX_BYTES);
        dmaCopyVram((unsigned char*)native->tilemap, 0x0000, GR__WAVE3_SNES_MAP_BYTES);
    }
#endif

    target->present_count++;
    return gr_hosted_profile_target_present(&target->staged);
}

GR_BackendSubmit gr_backend_snes(void)
{
    return gr_hosted_profile_backend_submit();
}

int gr_backend_snes_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_snes(out_caps);
    return 1;
}
