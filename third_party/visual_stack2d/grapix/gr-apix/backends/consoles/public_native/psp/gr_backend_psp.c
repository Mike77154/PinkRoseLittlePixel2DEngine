/* Canonical console backend source. status: public-native | platform: psp | sdk: PSPDEV / PSPSDK */
#include "../../gr_console_backends.h"
#include "../../common/gr_console_native_wave1_priv.h"
#include "../../common/gr_console_native_wave3_priv.h"

#include <string.h>
#include <stdlib.h>

#if defined(GR_APIX_CONSOLE_USE_PSPSDK)
#include <pspdisplay.h>
#endif

static void gr__psp_submit(void *user, const GR_Command *cmd)
{
    GR_BackendSubmit submit;
    GR_PSPTarget *target = (GR_PSPTarget*)user;

    if (!target || !cmd) return;
    submit = gr_hosted_profile_backend_submit();
    if (!submit) return;
    submit((void*)&target->staged, cmd);
}

static void gr__fill_caps_psp(GR_Caps *out_caps)
{
    if (!out_caps) return;
    gr_caps_make_framebuffer(out_caps);
    out_caps->supports_alpha = 1;
    out_caps->supports_additive = 1;
    out_caps->supports_scissor = 1;
    out_caps->supports_rotate = 1;
    out_caps->supports_scale = 1;
    out_caps->supports_affine = 1;
    out_caps->max_tex_w = 512;
    out_caps->max_tex_h = 512;
}

int gr_psp_target_init(GR_PSPTarget *target, gr_num width, gr_num height)
{
#if defined(GR_APIX_CONSOLE_USE_PSPSDK)
    size_t bytes;
#endif

    if (!target) return 0;
    memset(target, 0, sizeof(*target));
    if (!gr_hosted_profile_target_init(&target->staged, width, height, 0, 0, "psp"))
        return 0;

    target->native_width = 480;
    target->native_height = 272;
    target->front_buffer = 0;

#if defined(GR_APIX_CONSOLE_USE_PSPSDK)
    bytes = (size_t)512u * (size_t)target->native_height * sizeof(unsigned short);
    target->buffers[0] = (unsigned short*)malloc(bytes);
    target->buffers[1] = (unsigned short*)malloc(bytes);
    if (!target->buffers[0] || !target->buffers[1]) {
        gr_psp_target_shutdown(target);
        return 0;
    }
    memset(target->buffers[0], 0, bytes);
    memset(target->buffers[1], 0, bytes);

    sceDisplaySetMode(PSP_DISPLAY_MODE_LCD, target->native_width, target->native_height);
    sceDisplaySetFrameBuf(target->buffers[0], 512, PSP_DISPLAY_PIXEL_FORMAT_565, PSP_DISPLAY_SETBUF_NEXTFRAME);
    target->native_ready = 1;
#endif
    return 1;
}

void gr_psp_target_shutdown(GR_PSPTarget *target)
{
    if (!target) return;
    if (target->buffers[0]) free(target->buffers[0]);
    if (target->buffers[1]) free(target->buffers[1]);
    target->buffers[0] = target->buffers[1] = 0;
    gr_hosted_profile_target_shutdown(&target->staged);
    memset(target, 0, sizeof(*target));
}

gr_unum *gr_psp_target_pixels(GR_PSPTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels(&target->staged);
}

const gr_unum *gr_psp_target_pixels_const(const GR_PSPTarget *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels_const(&target->staged);
}

int gr_psp_target_present(GR_PSPTarget *target)
{
    const gr_unum *src;
#if defined(GR_APIX_CONSOLE_USE_PSPSDK)
    int back;
#endif
    if (!target) return 0;

    src = gr_hosted_profile_target_pixels_const(&target->staged);
    if (!src) return 0;

#if defined(GR_APIX_CONSOLE_USE_PSPSDK)
    if (!target->native_ready) {
        target->present_count++;
        return gr_hosted_profile_target_present(&target->staged);
    }

    back = target->front_buffer ^ 1;
    gr__wave3_blit_letterbox_rgb565(target->buffers[back],
                                    target->native_width,
                                    target->native_height,
                                    512,
                                    src,
                                    (int)target->staged.width,
                                    (int)target->staged.height,
                                    target->staged.stride_pixels,
                                    &target->present_x,
                                    &target->present_y,
                                    &target->present_w,
                                    &target->present_h);
    sceDisplayWaitVblankStart();
    sceDisplaySetFrameBuf(target->buffers[back], 512, PSP_DISPLAY_PIXEL_FORMAT_565, PSP_DISPLAY_SETBUF_NEXTFRAME);
    target->front_buffer = back;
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

GR_BackendSubmit gr_backend_psp(void)
{
    return gr__psp_submit;
}

int gr_backend_psp_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_psp(out_caps);
    return 1;
}
