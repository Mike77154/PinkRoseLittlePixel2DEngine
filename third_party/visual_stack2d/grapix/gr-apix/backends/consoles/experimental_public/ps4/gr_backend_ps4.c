/* Canonical console backend source. status: experimental-public | platform: ps4 | sdk: OpenOrbis */
/* Auto-generated profiled backend for PS4. */
#include "../../gr_console_backends.h"

static void gr__fill_caps_ps4(GR_Caps *out_caps)
{
    if (!out_caps) return;
    gr_caps_make_framebuffer(out_caps);
    out_caps->supports_alpha = 1;
    out_caps->supports_additive = 1;
    out_caps->supports_scissor = 1;
    out_caps->supports_rotate = 1;
    out_caps->supports_scale = 1;
    out_caps->supports_affine = 1;
    out_caps->max_tex_w = 4096;
    out_caps->max_tex_h = 4096;
}

GR_BackendSubmit gr_backend_ps4(void)
{
    return gr_hosted_profile_backend_submit();
}

int gr_backend_ps4_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_ps4(out_caps);
    return 1;
}
