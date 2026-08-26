#include "phase3_test_common.h"
#include <string.h>
#include "../rendimental/rendimental/rendimental.h"
#include "../rendimental/rendimental/rendimental_backend.h"
#include "../rendimental/rendimental/backends/common/rend_profiled_backends.h"

typedef struct RenBackendCase {
    const char *name;
    const Ren_WindowVTable *(*vt_fn)(void);
} RenBackendCase;

static int run_one_case(const RenBackendCase *tc)
{
    Ren_InitParams p;
    Ren_Instance *inst;
    Ren_Result rr;
    Ren_SoftFB_View view;
    const char *profile_name;
    void *pname;
    int center;

    rr = ren_register_window_backend(REN_WIN_BACKEND_DEFAULT, tc->vt_fn());
    TEST_ASSERT(rr == REN_OK);

    memset(&p, 0, sizeof(p));
    p.win_backend = REN_WIN_BACKEND_DEFAULT;
    p.gfx_backend = REN_GFX_BACKEND_SOFT_FB;
    p.win_desc.title = tc->name;
    p.win_desc.width = 64;
    p.win_desc.height = 64;

    inst = ren_create(&p);
    TEST_ASSERT(inst != 0);

    ren_begin_frame(inst);
    ren_clear(inst, 0xFF000000UL);
    ren_draw_rect(inst, 8, 8, 16, 16, 0xFFFF4000UL);
    ren_end_frame(inst);

    rr = ren_softfb_get_view(inst, &view);
    TEST_ASSERT(rr == REN_OK);
    TEST_ASSERT(view.pixels_bgra != 0);
    center = 10 * view.stride_bytes + 10 * 4;
    TEST_ASSERT(((unsigned char*)view.pixels_bgra)[center + 2] != 0);

    pname = ren_get_window(inst)->vt->query_interface(ren_get_window(inst), REN_IID_PROFILE_NAME);
    profile_name = (const char*)pname;
    TEST_ASSERT(profile_name != 0);
    TEST_ASSERT(profile_name[0] != '\0');

    ren_destroy(inst);
    return 1;
}

int main(void)
{
    int i;
    RenBackendCase cases[] = {
        { "gb", rendimental_gb_window_vtable },
        { "gba", rendimental_gba_window_vtable },
        { "n64", rendimental_n64_window_vtable },
        { "nds", rendimental_nds_window_vtable },
        { "nes", rendimental_nes_window_vtable },
        { "gamecube", rendimental_gamecube_window_vtable },
        { "wii", rendimental_wii_window_vtable },
        { "wii_u", rendimental_wii_u_window_vtable },
        { "dreamcast", rendimental_dreamcast_window_vtable },
        { "megadrive", rendimental_megadrive_window_vtable },
        { "ps1", rendimental_ps1_window_vtable },
        { "ps2", rendimental_ps2_window_vtable },
        { "ps3", rendimental_ps3_window_vtable },
        { "ps4", rendimental_ps4_window_vtable },
        { "ps5", rendimental_ps5_window_vtable },
        { "psp", rendimental_psp_window_vtable },
        { "saturn", rendimental_saturn_window_vtable },
        { "snes", rendimental_snes_window_vtable },
        { "xbox", rendimental_xbox_window_vtable },
        { "xbox360", rendimental_xbox360_window_vtable },
        { "xbox_one", rendimental_xbox_one_window_vtable },
        { "xbox_series_s", rendimental_xbox_series_s_window_vtable },
        { "linux32", rendimental_linux32_window_vtable },
        { "linux64", rendimental_linux64_window_vtable },
        { "macos32", rendimental_macos32_window_vtable },
        { "macos64", rendimental_macos64_window_vtable }
    };

    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); ++i) {
        if (!run_one_case(&cases[i])) {
            fprintf(stderr, "FAILED: %s\n", cases[i].name);
            return 1;
        }
    }

    printf("rendimental backend matrix ok\n");
    return 0;
}
