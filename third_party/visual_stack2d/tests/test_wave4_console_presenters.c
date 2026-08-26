#include "phase3_test_common.h"
#include <string.h>
#include "../rendimental/rendimental/rendimental.h"
#include "../rendimental/rendimental/rendimental_backend.h"
#include "../rendimental/rendimental/backends/common/rend_profiled_backends.h"

typedef struct Wave4PresenterCase {
    const char *name;
    const char *expected_profile;
    const Ren_WindowVTable *(*vt_fn)(void);
} Wave4PresenterCase;

static int run_one_case(const Wave4PresenterCase *tc)
{
    Ren_InitParams p;
    Ren_Instance *inst;
    Ren_Result rr;
    Ren_Window *win;
    const char *profile_name;
    void *native_handle;
    int size_w;
    int size_h;

    rr = ren_register_window_backend(REN_WIN_BACKEND_DEFAULT, tc->vt_fn());
    TEST_ASSERT(rr == REN_OK);

    memset(&p, 0, sizeof(p));
    p.win_backend = REN_WIN_BACKEND_DEFAULT;
    p.gfx_backend = REN_GFX_BACKEND_SOFT_FB;
    p.win_desc.title = tc->name;
    p.win_desc.width = 96;
    p.win_desc.height = 72;

    inst = ren_create(&p);
    TEST_ASSERT(inst != 0);

    ren_begin_frame(inst);
    ren_clear(inst, 0xFF000000UL);
    ren_draw_rect(inst, 12, 12, 22, 16, 0xFF55DD88UL);
    ren_end_frame(inst);

    win = ren_get_window(inst);
    TEST_ASSERT(win != 0);
    TEST_ASSERT(win->vt->query_interface(win, REN_IID_SOFTFB_ATTACH) != 0);

    profile_name = (const char*)win->vt->query_interface(win, REN_IID_PROFILE_NAME);
    TEST_ASSERT(profile_name != 0);
    TEST_ASSERT(strcmp(profile_name, tc->expected_profile) == 0);

    win->vt->get_client_size(win, &size_w, &size_h);
    TEST_ASSERT_EQ_INT(96, size_w);
    TEST_ASSERT_EQ_INT(72, size_h);

    native_handle = win->vt->get_native_handle(win);
    TEST_ASSERT(native_handle != 0);

    ren_destroy(inst);
    return 1;
}

int main(void)
{
    int i;
    Wave4PresenterCase cases[] = {
        { "gb", "Game Boy", rendimental_gb_window_vtable },
        { "gba", "GBA", rendimental_gba_window_vtable },
        { "nds", "Nintendo DS", rendimental_nds_window_vtable },
        { "nes", "NES", rendimental_nes_window_vtable }
    };

    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); ++i) {
        if (!run_one_case(&cases[i])) {
            fprintf(stderr, "FAILED: %s\n", cases[i].name);
            return 1;
        }
    }

    printf("wave4 console presenters ok\n");
    return 0;
}
