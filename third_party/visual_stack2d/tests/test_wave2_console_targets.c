#include "phase3_test_common.h"
#include <string.h>
#include "../grapix/gr-apix/gr_apix.h"
#include "../grapix/gr-apix/backends/consoles/gr_console_backends.h"

typedef struct Wave2Case {
    const char *name;
    int (*init_fn)(void *target, gr_num width, gr_num height);
    void (*shutdown_fn)(void *target);
    int (*present_fn)(void *target);
    GR_BackendSubmit (*backend_fn)(void);
    int (*caps_fn)(void *user_data, GR_Caps *out_caps);
    size_t target_size;
    int expected_native_w;
    int expected_native_h;
    int expected_max_tex_w;
    int expected_max_tex_h;
} Wave2Case;

static int run_one_case(const Wave2Case *tc)
{
    unsigned char storage[sizeof(GR_GameCubeTarget)];
    GR_ContextConfig cfg;
    GR_Context *ctx;
    const gr_unum *pixels;
    GR_Caps caps;
    GR_Color clear_c;
    GR_Color rect_c;
    long idx;

    memset(storage, 0, sizeof(storage));
    TEST_ASSERT(tc->target_size <= sizeof(storage));
    TEST_ASSERT(tc->init_fn((void*)storage, 64, 64) != 0);

    memset(&cfg, 0, sizeof(cfg));
    cfg.width = 64;
    cfg.height = 64;
    cfg.submit = tc->backend_fn();
    cfg.user_data = (void*)storage;
    cfg.get_caps = tc->caps_fn;
    cfg.fallback_policy = GR_FALLBACK_AUTO;
    ctx = gr_create_context_ex(&cfg);
    TEST_ASSERT(ctx != 0);

    memset(&caps, 0, sizeof(caps));
    TEST_ASSERT(tc->caps_fn((void*)storage, &caps) != 0);
    TEST_ASSERT(caps.family == GR_BACKEND_FAMILY_FRAMEBUFFER);
    TEST_ASSERT_EQ_INT(tc->expected_max_tex_w, caps.max_tex_w);
    TEST_ASSERT_EQ_INT(tc->expected_max_tex_h, caps.max_tex_h);
    TEST_ASSERT(caps.supports_alpha != 0);
    TEST_ASSERT(caps.supports_affine != 0);

    clear_c.value = GR_COLOR_VALUE_RGBA(0, 0, 0, 255);
    rect_c.value = GR_COLOR_VALUE_RGBA(64, 200, 255, 255);

    gr_clear(ctx, clear_c);
    TEST_ASSERT(gr_fill_rect(ctx, 8, 8, 20, 20, rect_c) == GR_OK);
    gr_present(ctx);
    TEST_ASSERT(tc->present_fn((void*)storage) != 0);

    if (strcmp(tc->name, "ps1") == 0) {
        GR_PS1Target *t = (GR_PS1Target*)(void*)storage;
        pixels = gr_ps1_target_pixels_const(t);
        TEST_ASSERT_EQ_INT(tc->expected_native_w, t->native_width);
        TEST_ASSERT_EQ_INT(tc->expected_native_h, t->native_height);
        TEST_ASSERT_EQ_ULONG(1ul, t->present_count);
        TEST_ASSERT_EQ_ULONG(1ul, t->staged.frame_counter);
#if defined(GR_APIX_CONSOLE_USE_PSN00BSDK)
        TEST_ASSERT_EQ_INT(1, t->native_ready);
        TEST_ASSERT(t->native_ctx != 0);
#else
        TEST_ASSERT_EQ_INT(0, t->native_ready);
        TEST_ASSERT_EQ_PTR(0, t->native_ctx);
#endif
    } else if (strcmp(tc->name, "ps2") == 0) {
        GR_PS2Target *t = (GR_PS2Target*)(void*)storage;
        pixels = gr_ps2_target_pixels_const(t);
        TEST_ASSERT_EQ_INT(tc->expected_native_w, t->native_width);
        TEST_ASSERT_EQ_INT(tc->expected_native_h, t->native_height);
        TEST_ASSERT_EQ_ULONG(1ul, t->present_count);
        TEST_ASSERT_EQ_ULONG(1ul, t->staged.frame_counter);
#if defined(GR_APIX_CONSOLE_USE_PS2SDK)
        TEST_ASSERT_EQ_INT(1, t->native_ready);
        TEST_ASSERT(t->native_ctx != 0);
#else
        TEST_ASSERT_EQ_INT(0, t->native_ready);
        TEST_ASSERT_EQ_PTR(0, t->native_ctx);
#endif
    } else if (strcmp(tc->name, "gamecube") == 0) {
        GR_GameCubeTarget *t = (GR_GameCubeTarget*)(void*)storage;
        pixels = gr_gamecube_target_pixels_const(t);
        TEST_ASSERT_EQ_INT(tc->expected_native_w, t->native_width);
        TEST_ASSERT_EQ_INT(tc->expected_native_h, t->native_height);
        TEST_ASSERT_EQ_ULONG(1ul, t->present_count);
        TEST_ASSERT_EQ_ULONG(1ul, t->staged.frame_counter);
#if defined(GR_APIX_CONSOLE_USE_LIBOGC)
        TEST_ASSERT_EQ_INT(1, t->native_ready);
        TEST_ASSERT(t->native_ctx != 0);
#else
        TEST_ASSERT_EQ_INT(0, t->native_ready);
        TEST_ASSERT_EQ_PTR(0, t->native_ctx);
#endif
    } else {
        GR_WiiTarget *t = (GR_WiiTarget*)(void*)storage;
        pixels = gr_wii_target_pixels_const(t);
        TEST_ASSERT_EQ_INT(tc->expected_native_w, t->native_width);
        TEST_ASSERT_EQ_INT(tc->expected_native_h, t->native_height);
        TEST_ASSERT_EQ_ULONG(1ul, t->present_count);
        TEST_ASSERT_EQ_ULONG(1ul, t->staged.frame_counter);
#if defined(GR_APIX_CONSOLE_USE_LIBOGC)
        TEST_ASSERT_EQ_INT(1, t->native_ready);
        TEST_ASSERT(t->native_ctx != 0);
#else
        TEST_ASSERT_EQ_INT(0, t->native_ready);
        TEST_ASSERT_EQ_PTR(0, t->native_ctx);
#endif
    }

    TEST_ASSERT(pixels != 0);
    idx = 12L * 64L + 12L;
    TEST_ASSERT(pixels[idx] != clear_c.value);

    gr_destroy_context(ctx);
    tc->shutdown_fn((void*)storage);
    return 1;
}

int main(void)
{
    int i;
    Wave2Case cases[] = {
        { "ps1", (int (*)(void*, gr_num, gr_num))gr_ps1_target_init,
          (void (*)(void*))gr_ps1_target_shutdown,
          (int (*)(void*))gr_ps1_target_present,
          gr_backend_psx, gr_backend_psx_get_caps,
          sizeof(GR_PS1Target), 320, 240, 320, 240 },
        { "ps2", (int (*)(void*, gr_num, gr_num))gr_ps2_target_init,
          (void (*)(void*))gr_ps2_target_shutdown,
          (int (*)(void*))gr_ps2_target_present,
          gr_backend_ps2, gr_backend_ps2_get_caps,
          sizeof(GR_PS2Target), 640, 448, 1024, 1024 },
        { "gamecube", (int (*)(void*, gr_num, gr_num))gr_gamecube_target_init,
          (void (*)(void*))gr_gamecube_target_shutdown,
          (int (*)(void*))gr_gamecube_target_present,
          gr_backend_gamecube, gr_backend_gamecube_get_caps,
          sizeof(GR_GameCubeTarget), 640, 480, 1024, 1024 },
        { "wii", (int (*)(void*, gr_num, gr_num))gr_wii_target_init,
          (void (*)(void*))gr_wii_target_shutdown,
          (int (*)(void*))gr_wii_target_present,
          gr_backend_wii, gr_backend_wii_get_caps,
          sizeof(GR_WiiTarget), 640, 480, 1024, 1024 }
    };

    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); ++i) {
        if (!run_one_case(&cases[i])) {
            fprintf(stderr, "FAILED: %s\n", cases[i].name);
            return 1;
        }
    }

    printf("wave2 console targets ok\n");
    return 0;
}
