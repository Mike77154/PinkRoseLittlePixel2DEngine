/* Canonical console backend source. status: public-native | platform: n64 | sdk: Libdragon */
#include "../../gr_console_backends.h"
#include "../../common/gr_console_native_wave1_priv.h"
#include "../../common/gr_console_native_wave3_priv.h"

#include <string.h>

#if defined(GR_APIX_CONSOLE_USE_LIBDRAGON)
#include <libdragon.h>
#endif

static void gr__n64_submit(void *user, const GR_Command *cmd)
{
    GR_BackendSubmit submit;
    GR_N64Target *target = (GR_N64Target*)user;

    if (!target || !cmd) return;
    submit = gr_hosted_profile_backend_submit();
    if (!submit) return;
    submit((void*)&target->staged, cmd);
}

static void gr__fill_caps_n64(GR_Caps *out_caps)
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

int gr_n64_target_init(GR_N64Target *target, gr_num width, gr_num height)
{
    if (!target) return 0;
    memset(target, 0, sizeof(*target));
    if (!gr_hosted_profile_target_init(&target->staged, width, height, 0, 0, "n64"))
        return 0;

    target->native_width = (width <= 320 && height <= 240) ? 320 : 640;
    target->native_height = (width <= 320 && height <= 240) ? 240 : 480;

#if defined(GR_APIX_CONSOLE_USE_LIBDRAGON)
    display_init((target->native_width <= 320) ? RESOLUTION_320x240 : RESOLUTION_640x480,
                 DEPTH_16_BPP,
                 2,
                 GAMMA_NONE,
                 FILTERS_DISABLED);
    target->native_ready = 1;
#endif
    return 1;
}

void gr_n64_target_shutdown(GR_N64Target *target)
{
    if (!target) return;
#if defined(GR_APIX_CONSOLE_USE_LIBDRAGON)
    if (target->native_ready) {
        display_close();
        target->native_ready = 0;
    }
#endif
    gr_hosted_profile_target_shutdown(&target->staged);
    memset(target, 0, sizeof(*target));
}

gr_unum *gr_n64_target_pixels(GR_N64Target *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels(&target->staged);
}

const gr_unum *gr_n64_target_pixels_const(const GR_N64Target *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels_const(&target->staged);
}

int gr_n64_target_present(GR_N64Target *target)
{
    const gr_unum *src;
#if defined(GR_APIX_CONSOLE_USE_LIBDRAGON)
    surface_t *surf;
    int dst_stride_pixels;
#endif
    if (!target) return 0;

    src = gr_hosted_profile_target_pixels_const(&target->staged);
    if (!src) return 0;

#if defined(GR_APIX_CONSOLE_USE_LIBDRAGON)
    if (!target->native_ready) {
        target->present_count++;
        return gr_hosted_profile_target_present(&target->staged);
    }

    surf = display_get();
    if (!surf || !surf->buffer) return 0;
    if (surface_get_format(surf) != FMT_RGBA16) return 0;

    dst_stride_pixels = (int)(surf->stride / 2);
    gr__wave3_blit_letterbox_rgba5551((unsigned short*)surf->buffer,
                                      (int)surf->width,
                                      (int)surf->height,
                                      dst_stride_pixels,
                                      src,
                                      (int)target->staged.width,
                                      (int)target->staged.height,
                                      target->staged.stride_pixels,
                                      &target->present_x,
                                      &target->present_y,
                                      &target->present_w,
                                      &target->present_h);
    display_show(surf);
#else
    gr__wave3_choose_letterbox(target->native_width,
                               target->native_height,
                               (int)target->staged.width,
                               (int)target->staged.height,
                               &target->present_x,
                               &target->present_y,
                               &target->present_w,
                               &target->present_h);
#endif

    target->present_count++;
    return gr_hosted_profile_target_present(&target->staged);
}

GR_BackendSubmit gr_backend_n64(void)
{
    return gr__n64_submit;
}

int gr_backend_n64_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_n64(out_caps);
    return 1;
}
