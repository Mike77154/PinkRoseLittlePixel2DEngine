#include "phase3_test_common.h"
#include <string.h>
#include "../grapix/gr-apix/gr_apix.h"
#include "../grapix/gr-apix/backends/consoles/gr_console_backends.h"

typedef struct Wave4Case {
    const char *name;
    int (*init_fn)(void *target, gr_num width, gr_num height);
    void (*shutdown_fn)(void *target);
    int (*present_fn)(void *target);
    GR_BackendSubmit (*backend_fn)(void);
    int (*caps_fn)(void *user_data, GR_Caps *out_caps);
    size_t target_size;
    int expected_native_w;
    int expected_native_h;
} Wave4Case;

static int run_one_case(const Wave4Case *tc)
{
    unsigned char storage[sizeof(GR_GBATarget) > sizeof(GR_NDSTarget) ?
                          (sizeof(GR_GBATarget) > sizeof(GR_NESTarget) ? sizeof(GR_GBATarget) : sizeof(GR_NESTarget)) :
                          (sizeof(GR_NDSTarget) > sizeof(GR_NESTarget) ? sizeof(GR_NDSTarget) : sizeof(GR_NESTarget))];
    GR_ContextConfig cfg;
    GR_Context *ctx;
    GR_Caps caps;
    GR_Color clear_c;
    GR_Color rect_c;
    const gr_unum *pixels;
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
    TEST_ASSERT(caps.family != GR_BACKEND_FAMILY_UNKNOWN);
    TEST_ASSERT_EQ_INT(tc->expected_native_w, caps.max_tex_w);
    TEST_ASSERT_EQ_INT(tc->expected_native_h, caps.max_tex_h);

    clear_c.value = GR_COLOR_VALUE_RGBA(0, 0, 0, 255);
    rect_c.value = GR_COLOR_VALUE_RGBA(180, 90, 255, 255);

    gr_clear(ctx, clear_c);
    TEST_ASSERT(gr_fill_rect(ctx, 8, 8, 18, 18, rect_c) == GR_OK);
    gr_present(ctx);
    TEST_ASSERT(tc->present_fn((void*)storage) != 0);

    if (strcmp(tc->name, "gba") == 0) {
        GR_GBATarget *t = (GR_GBATarget*)(void*)storage;
        pixels = gr_gba_target_pixels_const(t);
        TEST_ASSERT_EQ_INT(tc->expected_native_w, t->native_width);
        TEST_ASSERT_EQ_INT(tc->expected_native_h, t->native_height);
        TEST_ASSERT_EQ_ULONG(1ul, t->present_count);
        TEST_ASSERT_EQ_ULONG(1ul, t->staged.frame_counter);
#if defined(GR_APIX_CONSOLE_USE_LIBGBA)
        TEST_ASSERT_EQ_INT(1, t->native_ready);
        TEST_ASSERT(t->native_ctx != 0);
#else
        TEST_ASSERT_EQ_INT(0, t->native_ready);
        TEST_ASSERT_EQ_PTR(0, t->native_ctx);
#endif
    } else if (strcmp(tc->name, "nds") == 0) {
        GR_NDSTarget *t = (GR_NDSTarget*)(void*)storage;
        pixels = gr_nds_target_pixels_const(t);
        TEST_ASSERT_EQ_INT(tc->expected_native_w, t->native_width);
        TEST_ASSERT_EQ_INT(tc->expected_native_h, t->native_height);
        TEST_ASSERT_EQ_ULONG(1ul, t->present_count);
        TEST_ASSERT_EQ_ULONG(1ul, t->staged.frame_counter);
#if defined(GR_APIX_CONSOLE_USE_LIBNDS)
        TEST_ASSERT_EQ_INT(1, t->native_ready);
        TEST_ASSERT(t->native_ctx != 0);
#else
        TEST_ASSERT_EQ_INT(0, t->native_ready);
        TEST_ASSERT_EQ_PTR(0, t->native_ctx);
#endif
    } else if (strcmp(tc->name, "gb") == 0) {
        GR_GBTarget *t = (GR_GBTarget*)(void*)storage;
        pixels = gr_gb_target_pixels_const(t);
        TEST_ASSERT_EQ_INT(tc->expected_native_w, t->native_width);
        TEST_ASSERT_EQ_INT(tc->expected_native_h, t->native_height);
        TEST_ASSERT_EQ_ULONG(1ul, t->present_count);
        TEST_ASSERT_EQ_ULONG(1ul, t->staged.frame_counter);
#if defined(GR_APIX_CONSOLE_USE_GBDK)
        TEST_ASSERT_EQ_INT(1, t->native_ready);
        TEST_ASSERT(t->native_ctx != 0);
#else
        TEST_ASSERT_EQ_INT(0, t->native_ready);
        TEST_ASSERT_EQ_PTR(0, t->native_ctx);
#endif
    } else {
        GR_NESTarget *t = (GR_NESTarget*)(void*)storage;
        pixels = gr_nes_target_pixels_const(t);
        TEST_ASSERT_EQ_INT(tc->expected_native_w, t->native_width);
        TEST_ASSERT_EQ_INT(tc->expected_native_h, t->native_height);
        TEST_ASSERT_EQ_ULONG(1ul, t->present_count);
        TEST_ASSERT_EQ_ULONG(1ul, t->staged.frame_counter);
#if defined(GR_APIX_CONSOLE_USE_GBDK)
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
    Wave4Case cases[] = {
        { "gba", (int (*)(void*, gr_num, gr_num))gr_gba_target_init,
          (void (*)(void*))gr_gba_target_shutdown,
          (int (*)(void*))gr_gba_target_present,
          gr_backend_gba, gr_backend_gba_get_caps,
          sizeof(GR_GBATarget), 240, 160 },
        { "nds", (int (*)(void*, gr_num, gr_num))gr_nds_target_init,
          (void (*)(void*))gr_nds_target_shutdown,
          (int (*)(void*))gr_nds_target_present,
          gr_backend_nds, gr_backend_nds_get_caps,
          sizeof(GR_NDSTarget), 256, 192 },
        { "gb", (int (*)(void*, gr_num, gr_num))gr_gb_target_init,
          (void (*)(void*))gr_gb_target_shutdown,
          (int (*)(void*))gr_gb_target_present,
          gr_backend_gb, gr_backend_gb_get_caps,
          sizeof(GR_GBTarget), 160, 144 },
        { "nes", (int (*)(void*, gr_num, gr_num))gr_nes_target_init,
          (void (*)(void*))gr_nes_target_shutdown,
          (int (*)(void*))gr_nes_target_present,
          gr_backend_nes, gr_backend_nes_get_caps,
          sizeof(GR_NESTarget), 256, 240 }
    };

    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); ++i) {
        if (!run_one_case(&cases[i])) {
            fprintf(stderr, "FAILED: %s\n", cases[i].name);
            return 1;
        }
    }

    printf("wave4 console targets ok\n");
    return 0;
}
