#include "phase3_test_common.h"
#include <string.h>
#include "../grapix/gr-apix/gr_apix.h"
#include "../grapix/gr-apix/backends/consoles/gr_console_backends.h"

typedef struct Wave1Case {
    const char *name;
    int (*init_fn)(void *target, gr_num width, gr_num height);
    void (*shutdown_fn)(void *target);
    int (*present_fn)(void *target);
    GR_BackendSubmit (*backend_fn)(void);
    int (*caps_fn)(void *user_data, GR_Caps *out_caps);
    size_t target_size;
} Wave1Case;

static int run_one_case(const Wave1Case *tc)
{
    unsigned char storage[sizeof(GR_PSPTarget)];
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

    clear_c.value = GR_COLOR_VALUE_RGBA(0, 0, 0, 255);
    rect_c.value = GR_COLOR_VALUE_RGBA(255, 64, 32, 255);

    gr_clear(ctx, clear_c);
    TEST_ASSERT(gr_fill_rect(ctx, 4, 4, 20, 20, rect_c) == GR_OK);
    gr_present(ctx);
    TEST_ASSERT(tc->present_fn((void*)storage) != 0);

    if (strcmp(tc->name, "n64") == 0) {
        GR_N64Target *t = (GR_N64Target*)(void*)storage;
        pixels = gr_n64_target_pixels_const(t);
        TEST_ASSERT(t->present_count == 1ul);
        TEST_ASSERT(t->staged.frame_counter == 1ul);
    } else if (strcmp(tc->name, "dreamcast") == 0) {
        GR_DreamcastTarget *t = (GR_DreamcastTarget*)(void*)storage;
        pixels = gr_dreamcast_target_pixels_const(t);
        TEST_ASSERT(t->present_count == 1ul);
        TEST_ASSERT(t->staged.frame_counter == 1ul);
    } else {
        GR_PSPTarget *t = (GR_PSPTarget*)(void*)storage;
        pixels = gr_psp_target_pixels_const(t);
        TEST_ASSERT(t->present_count == 1ul);
        TEST_ASSERT(t->staged.frame_counter == 1ul);
    }

    TEST_ASSERT(pixels != 0);
    idx = 10L * 64L + 10L;
    TEST_ASSERT(pixels[idx] != clear_c.value);

    gr_destroy_context(ctx);
    tc->shutdown_fn((void*)storage);
    return 1;
}

int main(void)
{
    int i;
    Wave1Case cases[] = {
        { "n64", (int (*)(void*, gr_num, gr_num))gr_n64_target_init,
          (void (*)(void*))gr_n64_target_shutdown,
          (int (*)(void*))gr_n64_target_present,
          gr_backend_n64, gr_backend_n64_get_caps, sizeof(GR_N64Target) },
        { "dreamcast", (int (*)(void*, gr_num, gr_num))gr_dreamcast_target_init,
          (void (*)(void*))gr_dreamcast_target_shutdown,
          (int (*)(void*))gr_dreamcast_target_present,
          gr_backend_dreamcast, gr_backend_dreamcast_get_caps, sizeof(GR_DreamcastTarget) },
        { "psp", (int (*)(void*, gr_num, gr_num))gr_psp_target_init,
          (void (*)(void*))gr_psp_target_shutdown,
          (int (*)(void*))gr_psp_target_present,
          gr_backend_psp, gr_backend_psp_get_caps, sizeof(GR_PSPTarget) }
    };

    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); ++i) {
        if (!run_one_case(&cases[i])) {
            fprintf(stderr, "FAILED: %s\n", cases[i].name);
            return 1;
        }
    }

    printf("wave1 console targets ok\n");
    return 0;
}
