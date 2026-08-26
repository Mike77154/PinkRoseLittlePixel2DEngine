/* Canonical console backend source. status: public-native | platform: megadrive | sdk: SGDK */
#include "../../gr_console_backends.h"
#include "../../common/gr_console_native_wave3_priv.h"

#include <string.h>
#include <stdlib.h>

#if defined(GR_APIX_CONSOLE_USE_SGDK)
#include <genesis.h>

typedef struct GR_MegaDriveNative {
    unsigned char *indexed_frame;
    unsigned char *tile_bytes;
    unsigned short palette[16];
} GR_MegaDriveNative;
#endif

static void gr__fill_caps_megadrive(GR_Caps *out_caps)
{
    if (!out_caps) return;
    gr_caps_make_framebuffer(out_caps);
    out_caps->has_tiles = 1;
    out_caps->has_oam_sprites = 1;
    out_caps->max_colors = 64;
    out_caps->max_tex_w = GR__WAVE3_MD_W;
    out_caps->max_tex_h = GR__WAVE3_MD_H;
    out_caps->vram_upload_budget_bytes_per_frame = GR__WAVE3_MD_GFX_BYTES + 32;
}

int gr_megadrive_target_init(GR_MegaDriveTarget *target, gr_num width, gr_num height)
{
#if defined(GR_APIX_CONSOLE_USE_SGDK)
    GR_MegaDriveNative *native;
#endif
    if (!target) return 0;
    memset(target, 0, sizeof(*target));
    if (!gr_hosted_profile_target_init(&target->staged, width, height, 0, 0, "megadrive"))
        return 0;

    target->native_width = GR__WAVE3_MD_W;
    target->native_height = GR__WAVE3_MD_H;

#if defined(GR_APIX_CONSOLE_USE_SGDK)
    native = (GR_MegaDriveNative*)malloc(sizeof(*native));
    if (!native) {
        gr_hosted_profile_target_shutdown(&target->staged);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    native->indexed_frame = (unsigned char*)malloc((size_t)GR__WAVE3_MD_W * (size_t)GR__WAVE3_MD_H);
    native->tile_bytes = (unsigned char*)malloc((size_t)GR__WAVE3_MD_GFX_BYTES);
    if (!native->indexed_frame || !native->tile_bytes) {
        if (native->indexed_frame) free(native->indexed_frame);
        if (native->tile_bytes) free(native->tile_bytes);
        free(native);
        gr_hosted_profile_target_shutdown(&target->staged);
        return 0;
    }
    memset(native->indexed_frame, 0, (size_t)GR__WAVE3_MD_W * (size_t)GR__WAVE3_MD_H);
    memset(native->tile_bytes, 0, (size_t)GR__WAVE3_MD_GFX_BYTES);
    gr__wave3_build_md_palette(native->palette);

    VDP_setScreenWidth320();
    PAL_setPalette(PAL0, native->palette, CPU);
    target->native_ctx = (void*)native;
    target->native_ready = 1;
#endif
    return 1;
}

void gr_megadrive_target_shutdown(GR_MegaDriveTarget *target)
{
#if defined(GR_APIX_CONSOLE_USE_SGDK)
    GR_MegaDriveNative *native;
#endif
    if (!target) return;
#if defined(GR_APIX_CONSOLE_USE_SGDK)
    native = (GR_MegaDriveNative*)target->native_ctx;
    if (native) {
        if (native->indexed_frame) free(native->indexed_frame);
        if (native->tile_bytes) free(native->tile_bytes);
        free(native);
    }
#endif
    gr_hosted_profile_target_shutdown(&target->staged);
    memset(target, 0, sizeof(*target));
}

gr_unum *gr_megadrive_target_pixels(GR_MegaDriveTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels(&target->staged);
}

const gr_unum *gr_megadrive_target_pixels_const(const GR_MegaDriveTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels_const(&target->staged);
}

int gr_megadrive_target_present(GR_MegaDriveTarget *target)
{
    const gr_unum *src;
#if defined(GR_APIX_CONSOLE_USE_SGDK)
    GR_MegaDriveNative *native;
#endif
    if (!target) return 0;
    src = gr_hosted_profile_target_pixels_const(&target->staged);
    if (!src) return 0;

#if defined(GR_APIX_CONSOLE_USE_SGDK)
    native = (GR_MegaDriveNative*)target->native_ctx;
    if (target->native_ready && native) {
        gr__wave3_scale_to_md_index(native->indexed_frame,
                                    GR__WAVE3_MD_W,
                                    GR__WAVE3_MD_H,
                                    src,
                                    (int)target->staged.width,
                                    (int)target->staged.height,
                                    target->staged.stride_pixels);
        gr__wave3_pack_md_tiles(native->tile_bytes, native->indexed_frame);
        PAL_setPalette(PAL0, native->palette, CPU);
        VDP_loadTileData((const u32*)native->tile_bytes, TILE_USER_INDEX, GR__WAVE3_MD_TILE_COUNT, CPU);
        VDP_fillTileMapRectInc(BG_A,
                               TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                               0,
                               0,
                               GR__WAVE3_MD_TILE_W,
                               GR__WAVE3_MD_TILE_H);
        SYS_doVBlankProcess();
    }
#endif

    target->present_count++;
    return gr_hosted_profile_target_present(&target->staged);
}

GR_BackendSubmit gr_backend_megadrive(void)
{
    return gr_hosted_profile_backend_submit();
}

int gr_backend_megadrive_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_megadrive(out_caps);
    return 1;
}
