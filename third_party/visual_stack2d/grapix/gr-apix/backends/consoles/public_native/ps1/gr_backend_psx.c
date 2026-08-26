/* Canonical console backend source. status: public-native | platform: ps1 | sdk: PSn00bSDK */
#include "../../gr_console_backends.h"
#if defined(GR_APIX_CONSOLE_USE_PSN00BSDK)
#include "../../common/gr_console_native_wave2_psx.h"
#endif

#include <string.h>
#include <stdlib.h>

#if defined(GR_APIX_CONSOLE_USE_PSN00BSDK)
#include <psxgpu.h>

typedef struct GR_PS1Native {
    DISPENV disp[2];
    DRAWENV draw[2];
    RECT upload_rect[2];
    unsigned short *upload_pixels;
    int front_buffer;
} GR_PS1Native;
#endif

static void gr__ps1_submit(void *user, const GR_Command *cmd)
{
    GR_BackendSubmit submit;
    GR_PS1Target *target = (GR_PS1Target*)user;

    if (!target || !cmd) return;
    submit = gr_hosted_profile_backend_submit();
    if (!submit) return;
    submit((void*)&target->staged, cmd);
}

static void gr__fill_caps_ps1(GR_Caps *out_caps)
{
    if (!out_caps) return;
    gr_caps_make_framebuffer(out_caps);
    out_caps->supports_alpha = 1;
    out_caps->supports_additive = 1;
    out_caps->supports_scissor = 1;
    out_caps->supports_rotate = 1;
    out_caps->supports_scale = 1;
    out_caps->supports_affine = 1;
    out_caps->max_tex_w = 320;
    out_caps->max_tex_h = 240;
}

int gr_ps1_target_init(GR_PS1Target *target, gr_num width, gr_num height)
{
#if defined(GR_APIX_CONSOLE_USE_PSN00BSDK)
    GR_PS1Native *native;
#endif
    if (!target) return 0;
    memset(target, 0, sizeof(*target));
    if (!gr_hosted_profile_target_init(&target->staged, width, height, 0, 0, "ps1"))
        return 0;

    target->native_width = 320;
    target->native_height = 240;

#if defined(GR_APIX_CONSOLE_USE_PSN00BSDK)
    native = (GR_PS1Native*)malloc(sizeof(*native));
    if (!native) {
        gr_hosted_profile_target_shutdown(&target->staged);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    native->upload_pixels = (unsigned short*)malloc((size_t)target->native_width * (size_t)target->native_height * sizeof(unsigned short));
    if (!native->upload_pixels) {
        free(native);
        gr_hosted_profile_target_shutdown(&target->staged);
        return 0;
    }

    ResetGraph(0);
    SetDefDrawEnv(&native->draw[0], 0, 0, target->native_width, target->native_height);
    SetDefDispEnv(&native->disp[0], 0, 0, target->native_width, target->native_height);
    SetDefDrawEnv(&native->draw[1], 0, target->native_height, target->native_width, target->native_height);
    SetDefDispEnv(&native->disp[1], 0, target->native_height, target->native_width, target->native_height);
    setRGB0(&native->draw[0], 0, 0, 0);
    setRGB0(&native->draw[1], 0, 0, 0);
    native->draw[0].isbg = 1;
    native->draw[1].isbg = 1;
    native->upload_rect[0].x = 0;
    native->upload_rect[0].y = 0;
    native->upload_rect[0].w = (short)target->native_width;
    native->upload_rect[0].h = (short)target->native_height;
    native->upload_rect[1].x = 0;
    native->upload_rect[1].y = (short)target->native_height;
    native->upload_rect[1].w = (short)target->native_width;
    native->upload_rect[1].h = (short)target->native_height;
    PutDispEnv(&native->disp[0]);
    PutDrawEnv(&native->draw[1]);
    SetDispMask(1);
    target->native_ctx = (void*)native;
    target->native_ready = 1;
#endif
    return 1;
}

void gr_ps1_target_shutdown(GR_PS1Target *target)
{
#if defined(GR_APIX_CONSOLE_USE_PSN00BSDK)
    GR_PS1Native *native;
#endif
    if (!target) return;
#if defined(GR_APIX_CONSOLE_USE_PSN00BSDK)
    native = (GR_PS1Native*)target->native_ctx;
    if (native) {
        SetDispMask(0);
        if (native->upload_pixels) free(native->upload_pixels);
        free(native);
    }
#endif
    gr_hosted_profile_target_shutdown(&target->staged);
    memset(target, 0, sizeof(*target));
}

gr_unum *gr_ps1_target_pixels(GR_PS1Target *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels(&target->staged);
}

const gr_unum *gr_ps1_target_pixels_const(const GR_PS1Target *target)
{
    if (!target) return 0;
    return gr_hosted_profile_target_pixels_const(&target->staged);
}

int gr_ps1_target_present(GR_PS1Target *target)
{
    const gr_unum *src;
#if defined(GR_APIX_CONSOLE_USE_PSN00BSDK)
    GR_PS1Native *native;
#endif
    if (!target) return 0;
    src = gr_hosted_profile_target_pixels_const(&target->staged);
    if (!src) return 0;

#if defined(GR_APIX_CONSOLE_USE_PSN00BSDK)
    native = (GR_PS1Native*)target->native_ctx;
    if (target->native_ready && native && native->upload_pixels) {
        gr__wave2_blit_scale_psx1555(native->upload_pixels,
                                     target->native_width,
                                     target->native_height,
                                     target->native_width,
                                     src,
                                     (int)target->staged.width,
                                     (int)target->staged.height,
                                     target->staged.stride_pixels);
        DrawSync(0);
        VSync(0);
        LoadImage(&native->upload_rect[native->front_buffer], (unsigned int*)native->upload_pixels);
        DrawSync(0);
        PutDispEnv(&native->disp[native->front_buffer]);
        PutDrawEnv(&native->draw[native->front_buffer ^ 1]);
        SetDispMask(1);
        native->front_buffer ^= 1;
        target->front_buffer = native->front_buffer;
    }
#endif

    target->present_count++;
    return gr_hosted_profile_target_present(&target->staged);
}

GR_BackendSubmit gr_backend_psx(void)
{
    return gr__ps1_submit;
}

int gr_backend_psx_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_ps1(out_caps);
    return 1;
}
