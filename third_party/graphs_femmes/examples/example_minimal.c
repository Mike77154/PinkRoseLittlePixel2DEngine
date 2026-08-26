#include "graph_femme_text_overlay.h"

#if TEXTOVERLAY_ENABLE_GLYPH_LUT
static unsigned char g_glyph_lut[256];

static void my_init_glyph_lut(void)
{
    int i;

    for (i = 0; i < 256; ++i) {
        g_glyph_lut[i] = 8;
    }

    g_glyph_lut[(unsigned char)'I'] = 4;
    g_glyph_lut[(unsigned char)'L'] = 6;
    g_glyph_lut[(unsigned char)'M'] = 9;
    g_glyph_lut[(unsigned char)'W'] = 9;
}
#endif

/* Backend mínimo de ejemplo. Reemplaza estos stubs con tu motor. */
static void my_draw_text(
    void *user_data,
    const char *text,
    int len,
    int x,
    int y,
    int size,
    TextOverlayColor color
)
{
    (void)user_data;
    (void)text;
    (void)len;
    (void)x;
    (void)y;
    (void)size;
    (void)color;
}

int main(void)
{
    TextOverlayBackend backend;
    TextOverlayConfig cfg;
    TextOverlayRuntime rt;

    backend.user_data = 0;
    backend.draw_filled_rect = 0;
    backend.draw_text = my_draw_text;
    backend.measure_text = 0;

    textoverlay_config_default(&cfg);
    cfg.align_h = TEXT_OVERLAY_ALIGN_LEFT;
    cfg.text_align_h = TEXT_OVERLAY_ALIGN_LEFT;
    cfg.pos = TEXT_OVERLAY_POS_TOP;
    cfg.screen_margin_x = 4;
    cfg.screen_margin_y = 4;
    cfg.use_fallback_metrics = 1;
#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
    cfg.use_runtime_cache = 1;
#endif
#if TEXTOVERLAY_ENABLE_GLYPH_LUT
    my_init_glyph_lut();
    cfg.use_glyph_width_lut = 1;
    cfg.glyph_width_lut = g_glyph_lut;
    cfg.fallback_char_h = 8;
#endif

    textoverlay_runtime_init(&rt);
    textoverlay_show(&rt, "Hola\nNES", 0UL, 1000UL);

    textoverlay_draw(&backend, &rt, 256, 240, &cfg, 16UL);
    return 0;
}
