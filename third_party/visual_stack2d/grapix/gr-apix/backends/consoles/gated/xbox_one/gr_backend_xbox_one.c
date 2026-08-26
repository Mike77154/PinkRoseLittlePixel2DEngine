/* Canonical console backend source. status: gated | platform: xbox_one | sdk: Microsoft GDK / GDKX */
/* Auto-generated profiled backend for Xbox One. */
#include "../../gr_console_backends.h"

static void gr__fill_caps_xbox_one(GR_Caps *out_caps)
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

GR_BackendSubmit gr_backend_xbox_one(void)
{
    return gr_hosted_profile_backend_submit();
}

int gr_backend_xbox_one_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr__fill_caps_xbox_one(out_caps);
    return 1;
}
