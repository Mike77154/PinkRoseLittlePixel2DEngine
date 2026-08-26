/* Canonical console backend source. status: public-native | platform: xbox360 | sdk: LibXenon */
/* Auto-generated profiled backend for Xbox 360. */
#include "../../gr_console_backends.h"

static void gr__fill_caps_xbox_360(GR_Caps *out_caps)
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

GR_BackendSubmit gr_backend_xbox_360(void)
{
    return gr_hosted_profile_backend_submit();
}

int gr_backend_xbox_360_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_xbox_360(out_caps);
    return 1;
}

GR_BackendSubmit gr_backend_xbox360(void)
{
    return gr_backend_xbox_360();
}

int gr_backend_xbox360_get_caps(void *user_data, GR_Caps *out_caps)
{
    return gr_backend_xbox_360_get_caps(user_data, out_caps);
}
