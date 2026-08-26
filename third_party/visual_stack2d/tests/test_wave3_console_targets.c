#include "phase3_test_common.h"
#include <string.h>
#include "../grapix/gr-apix/gr_apix.h"
#include "../grapix/gr-apix/backends/consoles/gr_console_backends.h"

typedef struct Wave3Case {
    const char *name;
    int (*init_fn)(void *target, gr_num width, gr_num height);
    void (*shutdown_fn)(void *target);
    int (*present_fn)(void *target);
    GR_BackendSubmit (*backend_fn)(void);
    int (*caps_fn)(void *user_data, GR_Caps *out_caps);
    size_t target_size;
    int expected_native_w;
    int expected_native_h;
    int expect_native_stride;
} Wave3Case;

static int run_one_case(const Wave3Case *tc)
{
    unsigned char storage[sizeof(GR_SaturnTarget)];
    GR_ContextConfig cfg;
    GR_Context *ctx;
    GR_Caps caps;
    GR_Color clear_c;
    GR_Color rect_c;
    const gr_unum *pixels;
    long idx;

    memset(storage, 0, sizeof(storage));
    TEST_ASSERT(tc->target_size <= sizeof(storage));
    TEST_ASSERT(tc->init_fn((void*)storage, 96, 72) != 0);

    memset(&cfg, 0, sizeof(cfg));
    cfg.width = 96;
    cfg.height = 72;
    cfg.submit = tc->backend_fn();
    cfg.user_data = (void*)storage;
    cfg.get_caps = tc->caps_fn;
    cfg.fallback_policy = GR_FALLBACK_AUTO;
    ctx = gr_create_context_ex(&cfg);
    TEST_ASSERT(ctx != 0);

    memset(&caps, 0, sizeof(caps));
    TEST_ASSERT(tc->caps_fn((void*)storage, &caps) != 0);
    TEST_ASSERT(caps.family != GR_BACKEND_FAMILY_UNKNOWN);

    clear_c.value = GR_COLOR_VALUE_RGBA(0, 0, 0, 255);
    rect_c.value = GR_COLOR_VALUE_RGBA(255, 128, 40, 255);
    gr_clear(ctx, clear_c);
    TEST_ASSERT(gr_fill_rect(ctx, 10, 12, 24, 18, rect_c) == GR_OK);
    gr_present(ctx);
    TEST_ASSERT(tc->present_fn((void*)storage) != 0);

    if (strcmp(tc->name, "snes") == 0) {
        GR_SNESTarget *t = (GR_SNESTarget*)(void*)storage;
        pixels = gr_snes_target_pixels_const(t);
        TEST_ASSERT_EQ_INT(tc->expected_native_w, t->native_width);
        TEST_ASSERT_EQ_INT(tc->expected_native_h, t->native_height);
        TEST_ASSERT_EQ_ULONG(1ul, t->present_count);
    } else if (strcmp(tc->name, "megadrive") == 0) {
        GR_MegaDriveTarget *t = (GR_MegaDriveTarget*)(void*)storage;
        pixels = gr_megadrive_target_pixels_const(t);
        TEST_ASSERT_EQ_INT(tc->expected_native_w, t->native_width);
        TEST_ASSERT_EQ_INT(tc->expected_native_h, t->native_height);
        TEST_ASSERT_EQ_ULONG(1ul, t->present_count);
    } else if (strcmp(tc->name, "saturn") == 0) {
        GR_SaturnTarget *t = (GR_SaturnTarget*)(void*)storage;
        pixels = gr_saturn_target_pixels_const(t);
        TEST_ASSERT_EQ_INT(tc->expected_native_w, t->native_width);
        TEST_ASSERT_EQ_INT(tc->expected_native_h, t->native_height);
        TEST_ASSERT_EQ_INT(tc->expect_native_stride, t->native_stride_pixels);
        TEST_ASSERT_EQ_ULONG(1ul, t->present_count);
    } else if (strcmp(tc->name, "n64") == 0) {
        GR_N64Target *t = (GR_N64Target*)(void*)storage;
        pixels = gr_n64_target_pixels_const(t);
        TEST_ASSERT_EQ_INT(tc->expected_native_w, t->native_width);
        TEST_ASSERT_EQ_INT(tc->expected_native_h, t->native_height);
        TEST_ASSERT_EQ_ULONG(1ul, t->present_count);
    } else if (strcmp(tc->name, "dreamcast") == 0) {
        GR_DreamcastTarget *t = (GR_DreamcastTarget*)(void*)storage;
        pixels = gr_dreamcast_target_pixels_const(t);
        TEST_ASSERT_EQ_INT(tc->expected_native_w, t->native_width);
        TEST_ASSERT_EQ_INT(tc->expected_native_h, t->native_height);
        TEST_ASSERT_EQ_ULONG(1ul, t->present_count);
    } else {
        GR_PSPTarget *t = (GR_PSPTarget*)(void*)storage;
        pixels = gr_psp_target_pixels_const(t);
        TEST_ASSERT_EQ_INT(tc->expected_native_w, t->native_width);
        TEST_ASSERT_EQ_INT(tc->expected_native_h, t->native_height);
        TEST_ASSERT_EQ_ULONG(1ul, t->present_count);
    }

    TEST_ASSERT(pixels != 0);
    idx = 18L * 96L + 18L;
    TEST_ASSERT(pixels[idx] != clear_c.value);

    gr_destroy_context(ctx);
    tc->shutdown_fn((void*)storage);
    return 1;
}

int main(void)
{
    int i;
    Wave3Case cases[] = {
        { "snes", (int (*)(void*, gr_num, gr_num))gr_snes_target_init,
          (void (*)(void*))gr_snes_target_shutdown,
          (int (*)(void*))gr_snes_target_present,
          gr_backend_snes, gr_backend_snes_get_caps,
          sizeof(GR_SNESTarget), 256, 224, 0 },
        { "megadrive", (int (*)(void*, gr_num, gr_num))gr_megadrive_target_init,
          (void (*)(void*))gr_megadrive_target_shutdown,
          (int (*)(void*))gr_megadrive_target_present,
          gr_backend_megadrive, gr_backend_megadrive_get_caps,
          sizeof(GR_MegaDriveTarget), 320, 224, 0 },
        { "saturn", (int (*)(void*, gr_num, gr_num))gr_saturn_target_init,
          (void (*)(void*))gr_saturn_target_shutdown,
          (int (*)(void*))gr_saturn_target_present,
          gr_backend_saturn, gr_backend_saturn_get_caps,
          sizeof(GR_SaturnTarget), 320, 240, 512 },
        { "n64", (int (*)(void*, gr_num, gr_num))gr_n64_target_init,
          (void (*)(void*))gr_n64_target_shutdown,
          (int (*)(void*))gr_n64_target_present,
          gr_backend_n64, gr_backend_n64_get_caps,
          sizeof(GR_N64Target), 320, 240, 0 },
        { "dreamcast", (int (*)(void*, gr_num, gr_num))gr_dreamcast_target_init,
          (void (*)(void*))gr_dreamcast_target_shutdown,
          (int (*)(void*))gr_dreamcast_target_present,
          gr_backend_dreamcast, gr_backend_dreamcast_get_caps,
          sizeof(GR_DreamcastTarget), 320, 240, 0 },
        { "psp", (int (*)(void*, gr_num, gr_num))gr_psp_target_init,
          (void (*)(void*))gr_psp_target_shutdown,
          (int (*)(void*))gr_psp_target_present,
          gr_backend_psp, gr_backend_psp_get_caps,
          sizeof(GR_PSPTarget), 480, 272, 0 }
    };

    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); ++i) {
        if (!run_one_case(&cases[i])) {
            fprintf(stderr, "FAILED: %s\n", cases[i].name);
            return 1;
        }
    }

    printf("wave3 console targets ok\n");
    return 0;
}
