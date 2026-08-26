/* Canonical console backend source. status: public-native | platform: saturn | sdk: Yaul */
#include "../../gr_console_backends.h"
#include "../../common/gr_console_native_wave3_priv.h"

#include <string.h>
#include <stdlib.h>

#if defined(GR_APIX_CONSOLE_USE_YAUL)
#include <yaul.h>

typedef struct GR_SaturnNative {
    volatile unsigned short *vram;
} GR_SaturnNative;

static const vdp2_vram_cycp_t g_gr_saturn_vram_cycp = {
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

static void gr__fill_caps_saturn(GR_Caps *out_caps)
{
    if (!out_caps) return;
    gr_caps_make_framebuffer(out_caps);
    out_caps->supports_alpha = 1;
    out_caps->supports_additive = 1;
    out_caps->supports_scissor = 1;
    out_caps->supports_rotate = 1;
    out_caps->supports_scale = 1;
    out_caps->supports_affine = 1;
    out_caps->max_colors = 32768;
    out_caps->max_tex_w = GR__WAVE3_SATURN_STRIDE;
    out_caps->max_tex_h = 256;
}

int gr_saturn_target_init(GR_SaturnTarget *target, gr_num width, gr_num height)
{
#if defined(GR_APIX_CONSOLE_USE_YAUL)
    GR_SaturnNative *native;
    const vdp2_scrn_bitmap_format_t format = {
        VDP2_SCRN_NBG0,
        VDP2_SCRN_CCC_RGB_32768,
        VDP2_SCRN_BITMAP_SIZE_512X256,
        0x00000000,
        VDP2_VRAM_ADDR(0, 0x00000)
    };
#endif
    if (!target) return 0;
    memset(target, 0, sizeof(*target));
    if (!gr_hosted_profile_target_init(&target->staged, width, height, 0, 0, "saturn"))
        return 0;

    target->native_width = GR__WAVE3_SATURN_W;
    target->native_height = GR__WAVE3_SATURN_H;
    target->native_stride_pixels = GR__WAVE3_SATURN_STRIDE;

#if defined(GR_APIX_CONSOLE_USE_YAUL)
    native = (GR_SaturnNative*)malloc(sizeof(*native));
    if (!native) {
        gr_hosted_profile_target_shutdown(&target->staged);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    native->vram = (volatile unsigned short*)VDP2_VRAM_ADDR(0, 0x00000);

    vdp2_scrn_bitmap_format_set(&format);
    vdp2_scrn_priority_set(VDP2_SCRN_NBG0, 7);
    vdp2_scrn_display_set(VDP2_SCRN_DISP_NBG0);
    vdp2_vram_cycp_set(&g_gr_saturn_vram_cycp);
    vdp2_scrn_back_color_set(VDP2_VRAM_ADDR(3, 0x01FFFE), RGB1555(1, 0, 0, 0));
    vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE,
                              VDP2_TVMD_HORZ_NORMAL_A,
                              VDP2_TVMD_VERT_240);
    vdp2_tvmd_display_set();
    vdp2_sync();
    vdp2_sync_wait();

    target->native_ctx = (void*)native;
    target->native_ready = 1;
#endif
    return 1;
}

void gr_saturn_target_shutdown(GR_SaturnTarget *target)
{
#if defined(GR_APIX_CONSOLE_USE_YAUL)
    GR_SaturnNative *native;
#endif
    if (!target) return;
#if defined(GR_APIX_CONSOLE_USE_YAUL)
    native = (GR_SaturnNative*)target->native_ctx;
    if (native) free(native);
#endif
    gr_hosted_profile_target_shutdown(&target->staged);
    memset(target, 0, sizeof(*target));
}

gr_unum *gr_saturn_target_pixels(GR_SaturnTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels(&target->staged);
}

const gr_unum *gr_saturn_target_pixels_const(const GR_SaturnTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels_const(&target->staged);
}

int gr_saturn_target_present(GR_SaturnTarget *target)
{
    const gr_unum *src;
#if defined(GR_APIX_CONSOLE_USE_YAUL)
    GR_SaturnNative *native;
    int y;
#endif
    if (!target) return 0;
    src = gr_hosted_profile_target_pixels_const(&target->staged);
    if (!src) return 0;

#if defined(GR_APIX_CONSOLE_USE_YAUL)
    native = (GR_SaturnNative*)target->native_ctx;
    if (target->native_ready && native && native->vram) {
        for (y = 0; y < 256; ++y) {
            memset((void*)(native->vram + (long)y * (long)target->native_stride_pixels),
                   0,
                   (size_t)target->native_stride_pixels * sizeof(unsigned short));
        }
        gr__wave3_blit_scale_saturn1555((unsigned short*)native->vram,
                                        target->native_width,
                                        target->native_height,
                                        target->native_stride_pixels,
                                        src,
                                        (int)target->staged.width,
                                        (int)target->staged.height,
                                        target->staged.stride_pixels);
        vdp2_sync();
        vdp2_sync_wait();
    }
#endif

    target->present_count++;
    return gr_hosted_profile_target_present(&target->staged);
}

GR_BackendSubmit gr_backend_saturn(void)
{
    return gr_hosted_profile_backend_submit();
}

int gr_backend_saturn_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_saturn(out_caps);
    return 1;
}
