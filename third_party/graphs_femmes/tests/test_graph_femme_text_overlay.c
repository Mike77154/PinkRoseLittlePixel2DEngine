#include <stdio.h>
#include "graph_femme_text_overlay.h"

#define CHECK(expr) \
    do { \
        if (!(expr)) { \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); \
            return 1; \
        } \
    } while (0)

typedef struct TestBackendState {
    int rect_count;
    int last_rect_x;
    int last_rect_y;
    int last_rect_w;
    int last_rect_h;

    int text_count;
    int text_x[8];
    int text_y[8];
    int text_len[8];
    int text_size[8];

    int measure_count;
} TestBackendState;

static void test_draw_rect(
    void *user_data,
    int x,
    int y,
    int w,
    int h,
    TextOverlayColor color
)
{
    TestBackendState *state;
    (void)color;

    state = (TestBackendState *)user_data;
    state->rect_count += 1;
    state->last_rect_x = x;
    state->last_rect_y = y;
    state->last_rect_w = w;
    state->last_rect_h = h;
}

static void test_draw_text(
    void *user_data,
    const char *text,
    int len,
    int x,
    int y,
    int size,
    TextOverlayColor color
)
{
    TestBackendState *state;
    (void)text;
    (void)color;

    state = (TestBackendState *)user_data;
    if (state->text_count < 8) {
        state->text_x[state->text_count] = x;
        state->text_y[state->text_count] = y;
        state->text_len[state->text_count] = len;
        state->text_size[state->text_count] = size;
    }
    state->text_count += 1;
}

static void test_measure_text(
    void *user_data,
    const char *text,
    int len,
    int size,
    int *out_w,
    int *out_h
)
{
    TestBackendState *state;
    (void)text;
    (void)size;

    state = (TestBackendState *)user_data;
    if (state) {
        state->measure_count += 1;
    }

    *out_w = len * 10;
    *out_h = 5;
}

static void test_state_reset(TestBackendState *state)
{
    int i;

    state->rect_count = 0;
    state->last_rect_x = 0;
    state->last_rect_y = 0;
    state->last_rect_w = 0;
    state->last_rect_h = 0;
    state->text_count = 0;
    state->measure_count = 0;

    for (i = 0; i < 8; ++i) {
        state->text_x[i] = 0;
        state->text_y[i] = 0;
        state->text_len[i] = 0;
        state->text_size[i] = 0;
    }
}

static int test_defaults(void)
{
    TextOverlayConfig cfg;

    textoverlay_config_default(&cfg);
    CHECK(cfg.enabled == 1);
    CHECK(cfg.size == 8);
    CHECK(cfg.pad == 2);
    CHECK(cfg.line_spacing == 0);
    CHECK(cfg.align_h == TEXT_OVERLAY_ALIGN_CENTER);
    CHECK(cfg.text_align_h == TEXT_OVERLAY_ALIGN_INHERIT);
    CHECK(cfg.fallback_char_w == 8);
    CHECK(cfg.fallback_char_h == 8);
    CHECK(cfg.use_fallback_metrics == 0);
#if TEXTOVERLAY_ENABLE_GLYPH_LUT
    CHECK(cfg.use_glyph_width_lut == 0);
    CHECK(cfg.glyph_width_lut == 0);
#endif
#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
    CHECK(cfg.use_runtime_cache == 0);
#endif
    return 0;
}

static int test_measure_final_empty_line(void)
{
    TextOverlayConfig cfg;
    int w;
    int h;

    textoverlay_config_default(&cfg);
    cfg.line_spacing = 1;
    textoverlay_measure_block(0, "A\n", &cfg, &w, &h);
    CHECK(w == 8);
    CHECK(h == 17);

    textoverlay_measure_block(0, "\n\n", &cfg, &w, &h);
    CHECK(w == 0);
    CHECK(h == 26);
    return 0;
}

static int test_wrap_safe_activity(void)
{
    TextOverlayRuntime rt;
    TextOverlayTimeMs near_wrap;

    textoverlay_runtime_init(&rt);
    near_wrap = ~0UL - 2UL;

    textoverlay_show(&rt, "hola", near_wrap, 5UL);
    CHECK(textoverlay_is_active(&rt, near_wrap) == 1);
    CHECK(textoverlay_is_active(&rt, 1UL) == 1);
    CHECK(textoverlay_is_active(&rt, 3UL) == 0);
    return 0;
}

#if TEXTOVERLAY_ENABLE_TEXT_ALIGN && TEXTOVERLAY_ENABLE_BOX
static int test_text_alignment_separate(void)
{
    TextOverlayConfig cfg;
    TextOverlayRuntime rt;
    TextOverlayBackend backend;
    TestBackendState state;

    textoverlay_config_default(&cfg);
    textoverlay_runtime_init(&rt);

    cfg.align_h = TEXT_OVERLAY_ALIGN_LEFT;
    cfg.text_align_h = TEXT_OVERLAY_ALIGN_RIGHT;
    cfg.draw_box = 1;
    cfg.pad = 0;
    cfg.fallback_char_w = 8;
    cfg.fallback_char_h = 8;
    cfg.line_spacing = 0;

    rt.text = "A\nBB";
    rt.start_ms = 0;
    rt.duration_ms = 0;

    test_state_reset(&state);

    backend.user_data = &state;
    backend.draw_filled_rect = test_draw_rect;
    backend.draw_text = test_draw_text;
    backend.measure_text = 0;

    textoverlay_draw(&backend, &rt, 64, 32, &cfg, 0);

    CHECK(state.rect_count >= 1);
    CHECK(state.last_rect_w == 16);
    CHECK(state.text_count == 2);
    CHECK(state.text_x[0] == 8);
    CHECK(state.text_x[1] == 0);
    CHECK(state.text_y[0] == 0);
    CHECK(state.text_y[1] == 8);
    return 0;
}
#endif

#if TEXTOVERLAY_ENABLE_CLAMP && TEXTOVERLAY_ENABLE_BOX
static int test_clamp_and_margin(void)
{
    TextOverlayConfig cfg;
    TextOverlayRuntime rt;
    TextOverlayBackend backend;
    TestBackendState state;

    textoverlay_config_default(&cfg);
    textoverlay_runtime_init(&rt);

    cfg.align_h = TEXT_OVERLAY_ALIGN_RIGHT;
    cfg.text_align_h = TEXT_OVERLAY_ALIGN_INHERIT;
    cfg.draw_box = 1;
    cfg.pad = 2;
    cfg.screen_margin_x = 2;
    cfg.screen_margin_y = 1;
    cfg.clamp_to_viewport = 1;
    cfg.offset.x = 100;
    cfg.offset.y = 100;
    cfg.fallback_char_w = 8;
    cfg.fallback_char_h = 8;

    rt.text = "AB";
    rt.start_ms = 0;
    rt.duration_ms = 0;

    test_state_reset(&state);

    backend.user_data = &state;
    backend.draw_filled_rect = test_draw_rect;
    backend.draw_text = test_draw_text;
    backend.measure_text = 0;

    textoverlay_draw(&backend, &rt, 24, 16, &cfg, 0);

    CHECK(state.rect_count >= 1);
    CHECK(state.last_rect_x == 2);
    CHECK(state.last_rect_y == 3);
    CHECK(state.last_rect_w == 20);
    CHECK(state.last_rect_h == 12);
    return 0;
}
#endif

static int test_measure_callback_height_fallback(void)
{
    TextOverlayConfig cfg;
    TextOverlayBackend backend;
    TestBackendState state;
    int w;
    int h;

    textoverlay_config_default(&cfg);
    cfg.fallback_char_h = 7;
    cfg.line_spacing = 1;

    test_state_reset(&state);

    backend.user_data = &state;
    backend.draw_filled_rect = 0;
    backend.draw_text = test_draw_text;
    backend.measure_text = test_measure_text;

    textoverlay_measure_block(&backend, "ABC\n", &cfg, &w, &h);
#if TEXTOVERLAY_ENABLE_MEASURE_TEXT
    CHECK(w == 30);
    CHECK(h == 13);
    CHECK(state.measure_count == 1);
#else
    CHECK(w == 24);
    CHECK(h == 15);
    CHECK(state.measure_count == 0);
#endif
    return 0;
}

static int test_force_fallback_metrics(void)
{
    TextOverlayConfig cfg;
    TextOverlayBackend backend;
    TestBackendState state;
    int w;
    int h;

    textoverlay_config_default(&cfg);
    cfg.use_fallback_metrics = 1;
    cfg.fallback_char_w = 6;
    cfg.fallback_char_h = 7;
    cfg.line_spacing = 1;

    test_state_reset(&state);

    backend.user_data = &state;
    backend.draw_filled_rect = 0;
    backend.draw_text = test_draw_text;
    backend.measure_text = test_measure_text;

    textoverlay_measure_block(&backend, "ABC\nD", &cfg, &w, &h);
    CHECK(w == 18);
    CHECK(h == 15);
    CHECK(state.measure_count == 0);
    return 0;
}

static int test_simple_fixed_draw_path(void)
{
    TextOverlayConfig cfg;
    TextOverlayRuntime rt;
    TextOverlayBackend backend;
    TestBackendState state;

    textoverlay_config_default(&cfg);
    textoverlay_runtime_init(&rt);

    cfg.align_h = TEXT_OVERLAY_ALIGN_LEFT;
    cfg.text_align_h = TEXT_OVERLAY_ALIGN_LEFT;
    cfg.pos = TEXT_OVERLAY_POS_TOP;
    cfg.draw_box = 0;
    cfg.pad = 0;
    cfg.line_spacing = 1;
    cfg.screen_margin_x = 1;
    cfg.screen_margin_y = 4;
    cfg.offset.x = 2;
    cfg.offset.y = 5;
    cfg.use_fallback_metrics = 1;
    cfg.fallback_char_h = 8;

    rt.text = "A\nB";
    rt.start_ms = 0;
    rt.duration_ms = 0;

    test_state_reset(&state);

    backend.user_data = &state;
    backend.draw_filled_rect = test_draw_rect;
    backend.draw_text = test_draw_text;
    backend.measure_text = test_measure_text;

    textoverlay_draw(&backend, &rt, 64, 32, &cfg, 0);

    CHECK(state.rect_count == 0);
    CHECK(state.measure_count == 0);
    CHECK(state.text_count == 2);
    CHECK(state.text_x[0] == 3);
    CHECK(state.text_x[1] == 3);
    CHECK(state.text_y[0] == 9);
    CHECK(state.text_y[1] == 18);
    return 0;
}

#if TEXTOVERLAY_ENABLE_GLYPH_LUT
static int test_glyph_lut_measurement(void)
{
    unsigned char lut[256];
    TextOverlayConfig cfg;
    TextOverlayBackend backend;
    TestBackendState state;
    int i;
    int w;
    int h;

    for (i = 0; i < 256; ++i) {
        lut[i] = 2;
    }
    lut[(unsigned char)'A'] = 3;
    lut[(unsigned char)'B'] = 5;
    lut[(unsigned char)'C'] = 7;

    textoverlay_config_default(&cfg);
    cfg.use_glyph_width_lut = 1;
    cfg.glyph_width_lut = lut;
    cfg.fallback_char_h = 4;
    cfg.line_spacing = 1;

    test_state_reset(&state);

    backend.user_data = &state;
    backend.draw_filled_rect = 0;
    backend.draw_text = test_draw_text;
    backend.measure_text = test_measure_text;

    textoverlay_measure_block(&backend, "AB\nC", &cfg, &w, &h);
    CHECK(w == 8);
    CHECK(h == 9);
    CHECK(state.measure_count == 0);
    return 0;
}
#endif

#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE && TEXTOVERLAY_ENABLE_BOX && TEXTOVERLAY_ENABLE_MEASURE_TEXT
static int test_runtime_cache_reuses_measurements(void)
{
    TextOverlayConfig cfg;
    TextOverlayRuntime rt;
    TextOverlayBackend backend;
    TestBackendState state;
    int first_measure_count;

    textoverlay_config_default(&cfg);
    textoverlay_runtime_init(&rt);

    cfg.use_runtime_cache = 1;
    cfg.draw_box = 1;
    cfg.pad = 1;
    cfg.align_h = TEXT_OVERLAY_ALIGN_CENTER;
    cfg.text_align_h = TEXT_OVERLAY_ALIGN_CENTER;

    textoverlay_show(&rt, "AA\nB", 0UL, 0UL);

    test_state_reset(&state);
    backend.user_data = &state;
    backend.draw_filled_rect = test_draw_rect;
    backend.draw_text = test_draw_text;
    backend.measure_text = test_measure_text;

    textoverlay_draw(&backend, &rt, 64, 32, &cfg, 0UL);
    first_measure_count = state.measure_count;
    CHECK(first_measure_count == 2);
    CHECK(state.text_count == 2);

    textoverlay_draw(&backend, &rt, 64, 32, &cfg, 1UL);
    CHECK(state.measure_count == first_measure_count);
    CHECK(state.text_count == 4);
    return 0;
}

static int test_runtime_cache_manual_invalidate(void)
{
    TextOverlayConfig cfg;
    TextOverlayRuntime rt;
    TextOverlayBackend backend;
    TestBackendState state;
    char msg[2];

    textoverlay_config_default(&cfg);
    textoverlay_runtime_init(&rt);

    cfg.use_runtime_cache = 1;
    cfg.draw_box = 1;
    cfg.pad = 0;

    msg[0] = 'A';
    msg[1] = '\0';
    textoverlay_show(&rt, msg, 0UL, 0UL);

    test_state_reset(&state);
    backend.user_data = &state;
    backend.draw_filled_rect = test_draw_rect;
    backend.draw_text = test_draw_text;
    backend.measure_text = test_measure_text;

    textoverlay_draw(&backend, &rt, 64, 32, &cfg, 0UL);
    CHECK(state.measure_count == 1);

    msg[0] = 'B';
    textoverlay_runtime_invalidate_cache(&rt);
    textoverlay_draw(&backend, &rt, 64, 32, &cfg, 1UL);
    CHECK(state.measure_count == 2);
    return 0;
}
#endif

#if TEXTOVERLAY_ENABLE_SYSTEM
static int test_system_alloc_reuse(void)
{
    TextOverlayInstance instances[3];
    TextOverlaySystem sys;
    int a;
    int b;
    int c;
    int d;

    textoverlay_system_init(&sys, instances, 3);
    a = textoverlay_system_alloc(&sys);
    b = textoverlay_system_alloc(&sys);
    c = textoverlay_system_alloc(&sys);

    CHECK(a == 0);
    CHECK(b == 1);
    CHECK(c == 2);

    textoverlay_system_free(&sys, 1);
    d = textoverlay_system_alloc(&sys);
    CHECK(d == 1);
    return 0;
}
#endif

int main(void)
{
    CHECK(test_defaults() == 0);
    CHECK(test_measure_final_empty_line() == 0);
    CHECK(test_wrap_safe_activity() == 0);
#if TEXTOVERLAY_ENABLE_TEXT_ALIGN && TEXTOVERLAY_ENABLE_BOX
    CHECK(test_text_alignment_separate() == 0);
#endif
#if TEXTOVERLAY_ENABLE_CLAMP && TEXTOVERLAY_ENABLE_BOX
    CHECK(test_clamp_and_margin() == 0);
#endif
    CHECK(test_measure_callback_height_fallback() == 0);
    CHECK(test_force_fallback_metrics() == 0);
    CHECK(test_simple_fixed_draw_path() == 0);
#if TEXTOVERLAY_ENABLE_GLYPH_LUT
    CHECK(test_glyph_lut_measurement() == 0);
#endif
#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE && TEXTOVERLAY_ENABLE_BOX && TEXTOVERLAY_ENABLE_MEASURE_TEXT
    CHECK(test_runtime_cache_reuses_measurements() == 0);
    CHECK(test_runtime_cache_manual_invalidate() == 0);
#endif
#if TEXTOVERLAY_ENABLE_SYSTEM
    CHECK(test_system_alloc_reuse() == 0);
#endif

    printf("OK\n");
    return 0;
}
