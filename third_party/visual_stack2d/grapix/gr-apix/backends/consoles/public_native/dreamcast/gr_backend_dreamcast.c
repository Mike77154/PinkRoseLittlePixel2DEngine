/* Canonical console backend source. status: public-native | platform: dreamcast | sdk: KallistiOS */
#include "../../gr_console_backends.h"
#include "../../common/gr_console_native_wave1_priv.h"
#include "../../common/gr_console_native_wave3_priv.h"

#include <string.h>

#if defined(GR_APIX_CONSOLE_USE_KOS)
#include <kos.h>
#endif

static void gr__dreamcast_submit(void *user, const GR_Command *cmd)
{
    GR_BackendSubmit submit;
    GR_DreamcastTarget *target = (GR_DreamcastTarget*)user;

    if (!target || !cmd) return;
    submit = gr_hosted_profile_backend_submit();
    if (!submit) return;
    submit((void*)&target->staged, cmd);
}

static void gr__fill_caps_dreamcast(GR_Caps *out_caps)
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

int gr_dreamcast_target_init(GR_DreamcastTarget *target, gr_num width, gr_num height)
{
    if (!target) return 0;
    memset(target, 0, sizeof(*target));
    if (!gr_hosted_profile_target_init(&target->staged, width, height, 0, 0, "dreamcast"))
        return 0;

    target->native_width = (width <= 320 && height <= 240) ? 320 : 640;
    target->native_height = (width <= 320 && height <= 240) ? 240 : 480;

#if defined(GR_APIX_CONSOLE_USE_KOS)
    vid_set_mode(((target->native_width <= 320) ? DM_320x240 : DM_640x480) | DM_MULTIBUFFER,
                 PM_RGB565);
    target->native_ready = 1;
#endif
    return 1;
}

void gr_dreamcast_target_shutdown(GR_DreamcastTarget *target)
{
    if (!target) return;
    gr_hosted_profile_target_shutdown(&target->staged);
    memset(target, 0, sizeof(*target));
}

gr_unum *gr_dreamcast_target_pixels(GR_DreamcastTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels(&target->staged);
}

const gr_unum *gr_dreamcast_target_pixels_const(const GR_DreamcastTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels_const(&target->staged);
}

int gr_dreamcast_target_present(GR_DreamcastTarget *target)
{
    const gr_unum *src;
#if defined(GR_APIX_CONSOLE_USE_KOS)
    unsigned short *dst;
#endif
    if (!target) return 0;

    src = gr_hosted_profile_target_pixels_const(&target->staged);
    if (!src) return 0;

#if defined(GR_APIX_CONSOLE_USE_KOS)
    if (!target->native_ready) {
        target->present_count++;
        return gr_hosted_profile_target_present(&target->staged);
    }

    dst = (unsigned short*)vram_s;
    if (!dst) return 0;
    gr__wave3_blit_letterbox_rgb565(dst,
                                    target->native_width,
                                    target->native_height,
                                    target->native_width,
                                    src,
                                    (int)target->staged.width,
                                    (int)target->staged.height,
                                    target->staged.stride_pixels,
                                    &target->present_x,
                                    &target->present_y,
                                    &target->present_w,
                                    &target->present_h);
    vid_flip(-1);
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

GR_BackendSubmit gr_backend_dreamcast(void)
{
    return gr__dreamcast_submit;
}

int gr_backend_dreamcast_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_dreamcast(out_caps);
    return 1;
}
