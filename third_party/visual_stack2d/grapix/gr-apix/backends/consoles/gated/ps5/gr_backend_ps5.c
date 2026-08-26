/* Canonical console backend source. status: gated | platform: ps5 | sdk: PS5 payload sdk */
/* Auto-generated profiled backend for PS5. */
#include "../../gr_console_backends.h"

static void gr__fill_caps_ps5(GR_Caps *out_caps)
{
    if (!out_caps) return;
    gr_caps_make_framebuffer(out_caps);
    out_caps->supports_alpha = 1;
    out_caps->supports_additive = 1;
    out_caps->supports_scissor = 1;
    out_caps->supports_rotate = 1;
    out_caps->supports_scale = 1;
    out_caps->supports_affine = 1;
    out_caps->max_tex_w = 8192;
    out_caps->max_tex_h = 8192;
}

GR_BackendSubmit gr_backend_ps5(void)
{
    return gr_hosted_profile_backend_submit();
}

int gr_backend_ps5_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_ps5(out_caps);
    return 1;
}
