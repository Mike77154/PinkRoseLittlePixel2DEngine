/* Canonical console backend source. status: public-native | platform: ps3 | sdk: PSL1GHT */
/* Auto-generated profiled backend for PS3. */
#include "../../gr_console_backends.h"

static void gr__fill_caps_ps3(GR_Caps *out_caps)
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

GR_BackendSubmit gr_backend_ps3(void)
{
    return gr_hosted_profile_backend_submit();
}

int gr_backend_ps3_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_ps3(out_caps);
    return 1;
}
