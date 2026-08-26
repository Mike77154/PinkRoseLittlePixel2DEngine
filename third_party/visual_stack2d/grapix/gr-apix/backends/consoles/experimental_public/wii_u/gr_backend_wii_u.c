/* Canonical console backend source. status: experimental-public | platform: wii_u | sdk: WUT */
/* Auto-generated profiled backend for Wii U. */
#include "../../gr_console_backends.h"

static void gr__fill_caps_wii_u(GR_Caps *out_caps)
{
    if (!out_caps) return;
    gr_caps_make_framebuffer(out_caps);
    out_caps->supports_alpha = 1;
    out_caps->supports_additive = 1;
    out_caps->supports_scissor = 1;
    out_caps->supports_rotate = 1;
    out_caps->supports_scale = 1;
    out_caps->supports_affine = 1;
    out_caps->max_tex_w = 2048;
    out_caps->max_tex_h = 2048;
}

GR_BackendSubmit gr_backend_wii_u(void)
{
    return gr_hosted_profile_backend_submit();
}

int gr_backend_wii_u_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_wii_u(out_caps);
    return 1;
}
