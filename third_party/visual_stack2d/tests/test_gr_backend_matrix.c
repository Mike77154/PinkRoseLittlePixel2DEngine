#include "phase3_test_common.h"
#include <string.h>
#include "../grapix/gr-apix/gr_apix.h"
#include "../grapix/gr-apix/backends/consoles/gr_console_backends.h"
#include "../grapix/gr-apix/backends/common/gr_hosted_profile_backend.h"
#include "../grapix/gr-apix/backends/PC/portable/gr_backend_portable.h"
#include "../grapix/gr-apix/backends/PC/linux64/gr_stub_linux_64_gl_backend.h"
#include "../grapix/gr-apix/backends/PC/linux64/gr_stub_linux_64_vulkan_backend.h"
#include "../grapix/gr-apix/backends/PC/linux64/gr_stub_linux_64_wayland_backend.h"
#include "../grapix/gr-apix/backends/PC/linux64/gr_stub_linux_64_x11.h"
#include "../grapix/gr-apix/backends/PC/macos64/gr_allmacos64stubbackend.h"

typedef struct BackendCase {
    const char *name;
    GR_BackendSubmit (*submit_fn)(void);
    int (*caps_fn)(void *user_data, GR_Caps *out_caps);
} BackendCase;

static int run_one_case(const BackendCase *tc)
{
    GR_HostedProfileTarget target;
    GR_ContextConfig cfg;
    GR_Context *ctx;
    GR_Caps caps;
    GR_Color clear_c;
    GR_Color rect_c;
    const gr_unum *pixels;
    long idx;
    int ok;

    memset(&target, 0, sizeof(target));
    ok = gr_hosted_profile_target_init(&target, 64, 64, 0, 0, tc->name);
    TEST_ASSERT(ok);

    memset(&cfg, 0, sizeof(cfg));
    cfg.width = 64;
    cfg.height = 64;
    cfg.submit = tc->submit_fn();
    cfg.user_data = &target;
    cfg.get_caps = tc->caps_fn;
    cfg.fallback_policy = GR_FALLBACK_AUTO;
    ctx = gr_create_context_ex(&cfg);
    TEST_ASSERT(ctx != 0);

    memset(&caps, 0, sizeof(caps));
    TEST_ASSERT(tc->caps_fn(&target, &caps) != 0);
    TEST_ASSERT(caps.family != GR_BACKEND_FAMILY_UNKNOWN);

    clear_c.value = GR_COLOR_VALUE_RGBA(0, 0, 0, 255);
    rect_c.value = GR_COLOR_VALUE_RGBA(255, 32, 16, 255);

    gr_clear(ctx, clear_c);
    TEST_ASSERT(gr_fill_rect(ctx, 8, 8, 16, 16, rect_c) == GR_OK);
    gr_present(ctx);

    pixels = gr_hosted_profile_target_pixels_const(&target);
    TEST_ASSERT(pixels != 0);
    idx = 10 * (long)target.stride_pixels + 10;
    TEST_ASSERT(pixels[idx] != clear_c.value);

    gr_destroy_context(ctx);
    gr_hosted_profile_target_shutdown(&target);
    return 1;
}

int main(void)
{
    int i;
    BackendCase cases[] = {
        { "nes", gr_backend_nes, gr_backend_nes_get_caps },
        { "gb", gr_backend_gb, gr_backend_gb_get_caps },
        { "snes", gr_backend_snes, gr_backend_snes_get_caps },
        { "gba", gr_backend_gba, gr_backend_gba_get_caps },
        { "nds", gr_backend_nds, gr_backend_nds_get_caps },
        { "megadrive", gr_backend_megadrive, gr_backend_megadrive_get_caps },
        { "psx", gr_backend_psx, gr_backend_psx_get_caps },
        { "saturn", gr_backend_saturn, gr_backend_saturn_get_caps },
        { "dreamcast", gr_backend_dreamcast, gr_backend_dreamcast_get_caps },
        { "wii", gr_backend_wii, gr_backend_wii_get_caps },
        { "wii_u", gr_backend_wii_u, gr_backend_wii_u_get_caps },
        { "gamecube", gr_backend_gamecube, gr_backend_gamecube_get_caps },
        { "ps2", gr_backend_ps2, gr_backend_ps2_get_caps },
        { "psp", gr_backend_psp, gr_backend_psp_get_caps },
        { "ps3", gr_backend_ps3, gr_backend_ps3_get_caps },
        { "ps4", gr_backend_ps4, gr_backend_ps4_get_caps },
        { "ps5", gr_backend_ps5, gr_backend_ps5_get_caps },
        { "xbox", gr_backend_xbox, gr_backend_xbox_get_caps },
        { "xbox_360", gr_backend_xbox_360, gr_backend_xbox_360_get_caps },
        { "xbox_one", gr_backend_xbox_one, gr_backend_xbox_one_get_caps },
        { "xbox_series_s", gr_backend_xbox_series_s, gr_backend_xbox_series_s_get_caps },
        { "n64", gr_backend_n64, gr_backend_n64_get_caps },
        { "linux64_gl", gr_backend_linux64_gl, gr_backend_linux64_gl_get_caps },
        { "linux64_vulkan", gr_backend_linux64_vulkan, gr_backend_linux64_vulkan_get_caps },
        { "linux64_wayland", gr_backend_linux64_wayland, gr_backend_linux64_wayland_get_caps },
        { "linux64_x11", gr_backend_linux64_x11, gr_backend_linux64_x11_get_caps },
        { "macos64", gr_backend_macos64, gr_backend_macos64_get_caps },
        { "portable_sw", gr_backend_sw, gr_sw_backend_get_caps }
    };

    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); ++i) {
        if (!run_one_case(&cases[i])) {
            fprintf(stderr, "FAILED: %s\n", cases[i].name);
            return 1;
        }
    }

    printf("gr backend matrix ok\n");
    return 0;
}
