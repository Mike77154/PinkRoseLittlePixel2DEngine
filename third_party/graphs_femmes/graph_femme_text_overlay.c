#include "graph_femme_text_overlay.h"

#define TEXTOVERLAY_DEFAULT_SIZE 8
#define TEXTOVERLAY_DEFAULT_PAD  2
#define TEXTOVERLAY_DEFAULT_CHAR 8

#define TEXTOVERLAY_MEASURE_MODE_FIXED   0
#define TEXTOVERLAY_MEASURE_MODE_LUT     1
#define TEXTOVERLAY_MEASURE_MODE_BACKEND 2
#define TEXTOVERLAY_CACHE_U16_MAX 65535UL

/* ---------------------------------------------------------------------- */
/* Helpers internos                                                       */
/* ---------------------------------------------------------------------- */

static int textoverlay_resolve_size(const TextOverlayConfig *cfg)
{
    int size;

    size = TEXTOVERLAY_DEFAULT_SIZE;
    if (cfg && cfg->size > 0) {
        size = cfg->size;
    }
    return size;
}

static int textoverlay_resolve_pad(const TextOverlayConfig *cfg)
{
    if (cfg && cfg->pad > 0) {
        return cfg->pad;
    }
    return 0;
}

static int textoverlay_resolve_line_spacing(const TextOverlayConfig *cfg)
{
    if (cfg && cfg->line_spacing > 0) {
        return cfg->line_spacing;
    }
    return 0;
}

static int textoverlay_resolve_margin_x(const TextOverlayConfig *cfg)
{
    if (cfg && cfg->screen_margin_x > 0) {
        return cfg->screen_margin_x;
    }
    return 0;
}

static int textoverlay_resolve_margin_y(const TextOverlayConfig *cfg)
{
    if (cfg && cfg->screen_margin_y > 0) {
        return cfg->screen_margin_y;
    }
    return 0;
}

static int textoverlay_resolve_fallback_char_w(const TextOverlayConfig *cfg)
{
    int size;

    size = textoverlay_resolve_size(cfg);
    if (cfg && cfg->fallback_char_w > 0) {
        return cfg->fallback_char_w;
    }
    if (size > 0) {
        return size;
    }
    return TEXTOVERLAY_DEFAULT_CHAR;
}

static int textoverlay_resolve_fallback_char_h(const TextOverlayConfig *cfg)
{
    int size;

    size = textoverlay_resolve_size(cfg);
    if (cfg && cfg->fallback_char_h > 0) {
        return cfg->fallback_char_h;
    }
    if (size > 0) {
        return size;
    }
    return TEXTOVERLAY_DEFAULT_CHAR;
}

#if TEXTOVERLAY_ENABLE_MEASURE_TEXT
static int textoverlay_resolve_use_fallback_metrics(const TextOverlayConfig *cfg)
{
    if (cfg && cfg->use_fallback_metrics) {
        return 1;
    }
    return 0;
}
#endif

#if TEXTOVERLAY_ENABLE_GLYPH_LUT
static int textoverlay_resolve_use_glyph_lut(const TextOverlayConfig *cfg)
{
    if (cfg && cfg->use_glyph_width_lut && cfg->glyph_width_lut) {
        return 1;
    }
    return 0;
}
#endif

#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
static int textoverlay_resolve_use_runtime_cache(const TextOverlayConfig *cfg)
{
    if (cfg && cfg->use_runtime_cache) {
        return 1;
    }
    return 0;
}
#endif

static TextOverlayPos textoverlay_resolve_pos(const TextOverlayConfig *cfg)
{
    if (cfg) {
        if (cfg->pos == TEXT_OVERLAY_POS_CENTER) {
            return TEXT_OVERLAY_POS_CENTER;
        }
        if (cfg->pos == TEXT_OVERLAY_POS_BOTTOM) {
            return TEXT_OVERLAY_POS_BOTTOM;
        }
    }
    return TEXT_OVERLAY_POS_TOP;
}

static TextOverlayAlignH textoverlay_resolve_block_align(const TextOverlayConfig *cfg)
{
    if (cfg) {
        if (cfg->align_h == TEXT_OVERLAY_ALIGN_LEFT) {
            return TEXT_OVERLAY_ALIGN_LEFT;
        }
        if (cfg->align_h == TEXT_OVERLAY_ALIGN_RIGHT) {
            return TEXT_OVERLAY_ALIGN_RIGHT;
        }
    }
    return TEXT_OVERLAY_ALIGN_CENTER;
}

static TextOverlayAlignH textoverlay_resolve_text_align(const TextOverlayConfig *cfg)
{
#if TEXTOVERLAY_ENABLE_TEXT_ALIGN
    TextOverlayAlignH align;

    align = textoverlay_resolve_block_align(cfg);
    if (!cfg) {
        return align;
    }

    if (cfg->text_align_h == TEXT_OVERLAY_ALIGN_LEFT) {
        return TEXT_OVERLAY_ALIGN_LEFT;
    }
    if (cfg->text_align_h == TEXT_OVERLAY_ALIGN_RIGHT) {
        return TEXT_OVERLAY_ALIGN_RIGHT;
    }
    if (cfg->text_align_h == TEXT_OVERLAY_ALIGN_CENTER) {
        return TEXT_OVERLAY_ALIGN_CENTER;
    }
    return align;
#else
    (void)cfg;
    return TEXT_OVERLAY_ALIGN_LEFT;
#endif
}

#if TEXTOVERLAY_ENABLE_CLAMP
static int textoverlay_clamp_value(int value, int min_value, int max_value)
{
    if (max_value < min_value) {
        return min_value;
    }
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}
#endif

static int textoverlay_measure_mode(
    const TextOverlayBackend *backend,
    const TextOverlayConfig *cfg
)
{
#if TEXTOVERLAY_ENABLE_GLYPH_LUT
    if (textoverlay_resolve_use_glyph_lut(cfg)) {
        return TEXTOVERLAY_MEASURE_MODE_LUT;
    }
#endif
#if TEXTOVERLAY_ENABLE_MEASURE_TEXT
    if (!textoverlay_resolve_use_fallback_metrics(cfg) &&
        backend && backend->measure_text) {
        return TEXTOVERLAY_MEASURE_MODE_BACKEND;
    }
#else
    (void)backend;
    (void)cfg;
#endif
    return TEXTOVERLAY_MEASURE_MODE_FIXED;
}

static int textoverlay_mode_has_constant_line_height(int measure_mode)
{
    if (measure_mode == TEXTOVERLAY_MEASURE_MODE_BACKEND) {
        return 0;
    }
    return 1;
}

#if TEXTOVERLAY_ENABLE_GLYPH_LUT
static int textoverlay_lut_measure_width(
    const unsigned char *glyph_width_lut,
    const char *text,
    int len,
    int fallback_char_w
)
{
    int i;
    int w;

    w = 0;
    for (i = 0; i < len; ++i) {
        unsigned char ch;
        int char_w;

        ch = (unsigned char)text[i];
        char_w = (int)glyph_width_lut[ch];
        if (char_w <= 0) {
            char_w = fallback_char_w;
        }
        w += char_w;
    }
    return w;
}
#endif

static void textoverlay_measure_line_mode(
    const TextOverlayBackend *backend,
    const char *text,
    int len,
    const TextOverlayConfig *cfg,
    int measure_mode,
    int *out_w,
    int *out_h
)
{
    int w;
    int h;
    int char_w;
    int char_h;
    int size;
    int need_w;
    int need_h;
    const char *p;

    need_w = (out_w != 0);
    need_h = (out_h != 0);
    if (!need_w && !need_h) {
        return;
    }

    size = textoverlay_resolve_size(cfg);
    char_w = textoverlay_resolve_fallback_char_w(cfg);
    char_h = textoverlay_resolve_fallback_char_h(cfg);
    w = 0;
    h = 0;

    if (len < 0) {
        len = 0;
        p = text;
        while (p && *p) {
            ++len;
            ++p;
        }
    }

    if (len == 0) {
        w = 0;
        h = char_h;
    } else if (measure_mode == TEXTOVERLAY_MEASURE_MODE_FIXED) {
        w = char_w * len;
        h = char_h;
    } else if (measure_mode == TEXTOVERLAY_MEASURE_MODE_LUT) {
#if TEXTOVERLAY_ENABLE_GLYPH_LUT
        w = textoverlay_lut_measure_width(cfg->glyph_width_lut, text, len, char_w);
        h = char_h;
#else
        w = char_w * len;
        h = char_h;
#endif
    } else {
        backend->measure_text(
            backend->user_data,
            text,
            len,
            size,
            &w,
            &h
        );

        if (w < 0) {
            w = 0;
        }
        if (h <= 0) {
            h = char_h;
        }
    }

    if (out_w) {
        *out_w = w;
    }
    if (out_h) {
        *out_h = h;
    }
}

static void textoverlay_measure_block_fixed(
    const char *text,
    const TextOverlayConfig *cfg,
    int measure_mode,
    int need_w,
    int need_h,
    int *out_block_w,
    int *out_block_h
)
{
    const char *p;
    int max_w;
    int cur_w;
    int line_count;
    int char_w;
    int char_h;
    int line_spacing;

    if (out_block_w) {
        *out_block_w = 0;
    }
    if (out_block_h) {
        *out_block_h = 0;
    }

    if (!text || text[0] == '\0' || (!need_w && !need_h)) {
        return;
    }

    max_w = 0;
    cur_w = 0;
    line_count = 1;
    p = text;
    char_w = textoverlay_resolve_fallback_char_w(cfg);
    char_h = textoverlay_resolve_fallback_char_h(cfg);

    while (*p) {
        if (*p == '\n') {
            if (cur_w > max_w) {
                max_w = cur_w;
            }
            cur_w = 0;
            ++line_count;
        } else {
            if (measure_mode == TEXTOVERLAY_MEASURE_MODE_LUT) {
#if TEXTOVERLAY_ENABLE_GLYPH_LUT
                int glyph_w;
                unsigned char ch;

                ch = (unsigned char)(*p);
                glyph_w = (int)cfg->glyph_width_lut[ch];
                if (glyph_w <= 0) {
                    glyph_w = char_w;
                }
                cur_w += glyph_w;
#else
                cur_w += char_w;
#endif
            } else {
                cur_w += char_w;
            }
        }
        ++p;
    }

    if (cur_w > max_w) {
        max_w = cur_w;
    }

    line_spacing = textoverlay_resolve_line_spacing(cfg);

    if (out_block_w) {
        *out_block_w = need_w ? max_w : 0;
    }
    if (out_block_h) {
        if (need_h) {
            *out_block_h = (line_count * char_h) +
                           ((line_count - 1) * line_spacing);
        } else {
            *out_block_h = 0;
        }
    }
}

static void textoverlay_measure_block_internal(
    const TextOverlayBackend *backend,
    const char *text,
    const TextOverlayConfig *cfg,
    int need_w,
    int need_h,
    int *out_block_w,
    int *out_block_h
)
{
    const char *p;
    int max_w;
    int total_h;
    int line_count;
    int line_spacing;
    int measure_mode;

    if (out_block_w) {
        *out_block_w = 0;
    }
    if (out_block_h) {
        *out_block_h = 0;
    }

    if (!text || text[0] == '\0' || (!need_w && !need_h)) {
        return;
    }

    measure_mode = textoverlay_measure_mode(backend, cfg);
    if (measure_mode != TEXTOVERLAY_MEASURE_MODE_BACKEND) {
        textoverlay_measure_block_fixed(
            text,
            cfg,
            measure_mode,
            need_w,
            need_h,
            out_block_w,
            out_block_h
        );
        return;
    }

    line_spacing = textoverlay_resolve_line_spacing(cfg);
    max_w = 0;
    total_h = 0;
    line_count = 0;
    p = text;

    for (;;) {
        const char *line_start;
        int len;
        int line_w;
        int line_h;

        line_start = p;
        len = 0;
        while (p[len] != '\0' && p[len] != '\n') {
            ++len;
        }

        line_w = 0;
        line_h = 0;
        textoverlay_measure_line_mode(
            backend,
            line_start,
            len,
            cfg,
            measure_mode,
            need_w ? &line_w : 0,
            need_h ? &line_h : 0
        );

        if (need_w && line_w > max_w) {
            max_w = line_w;
        }

        if (need_h) {
            if (line_count > 0) {
                total_h += line_spacing;
            }
            total_h += line_h;
        }

        ++line_count;
        p += len;

        if (*p == '\n') {
            ++p;
            if (*p == '\0') {
                line_w = 0;
                line_h = 0;
                textoverlay_measure_line_mode(
                    backend,
                    p,
                    0,
                    cfg,
                    measure_mode,
                    need_w ? &line_w : 0,
                    need_h ? &line_h : 0
                );

                if (need_w && line_w > max_w) {
                    max_w = line_w;
                }
                if (need_h) {
                    total_h += line_spacing;
                    total_h += line_h;
                }
                break;
            }
            continue;
        }
        break;
    }

    if (out_block_w) {
        *out_block_w = need_w ? max_w : 0;
    }
    if (out_block_h) {
        *out_block_h = need_h ? total_h : 0;
    }
}

static int textoverlay_can_use_simple_layout(const TextOverlayConfig *cfg)
{
    if (textoverlay_resolve_pos(cfg) != TEXT_OVERLAY_POS_TOP) {
        return 0;
    }
    if (textoverlay_resolve_block_align(cfg) != TEXT_OVERLAY_ALIGN_LEFT) {
        return 0;
    }
    if (textoverlay_resolve_text_align(cfg) != TEXT_OVERLAY_ALIGN_LEFT) {
        return 0;
    }
#if TEXTOVERLAY_ENABLE_BOX
    if (cfg && cfg->draw_box) {
        return 0;
    }
#endif
#if TEXTOVERLAY_ENABLE_CLAMP
    if (cfg && cfg->clamp_to_viewport) {
        return 0;
    }
#endif
    return 1;
}

#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
static int textoverlay_cache_line_fits(
    unsigned long start_off,
    int len,
    int w,
    int h
)
{
    if ((unsigned long)len > TEXTOVERLAY_CACHE_U16_MAX) {
        return 0;
    }
    if ((unsigned long)w > TEXTOVERLAY_CACHE_U16_MAX) {
        return 0;
    }
    if ((unsigned long)h > TEXTOVERLAY_CACHE_U16_MAX) {
        return 0;
    }
    if (start_off > TEXTOVERLAY_CACHE_U16_MAX) {
        return 0;
    }
    return 1;
}

void textoverlay_runtime_invalidate_cache(TextOverlayRuntime *rt)
{
    if (!rt) {
        return;
    }
    rt->cache_valid = 0;
    rt->cache_mode = TEXTOVERLAY_MEASURE_MODE_FIXED;
    rt->cache_line_count = 0;
    rt->cache_lines_complete = 0;
    rt->cache_block_w = 0;
    rt->cache_block_h = 0;
    rt->cache_size = 0;
    rt->cache_line_spacing = 0;
    rt->cache_fallback_char_w = 0;
    rt->cache_fallback_char_h = 0;
    rt->cache_text = 0;
    rt->cache_backend_user_data = 0;
    rt->cache_measure_text = 0;
#if TEXTOVERLAY_ENABLE_GLYPH_LUT
    rt->cache_glyph_width_lut = 0;
#endif
}

static int textoverlay_runtime_cache_matches(
    const TextOverlayRuntime *rt,
    const TextOverlayBackend *backend,
    const TextOverlayConfig *cfg,
    int measure_mode
)
{
    if (!rt || !rt->cache_valid) {
        return 0;
    }
    if (rt->cache_text != rt->text) {
        return 0;
    }
    if (rt->cache_mode != measure_mode) {
        return 0;
    }
    if (rt->cache_size != textoverlay_resolve_size(cfg)) {
        return 0;
    }
    if (rt->cache_line_spacing != textoverlay_resolve_line_spacing(cfg)) {
        return 0;
    }
    if (rt->cache_fallback_char_w != textoverlay_resolve_fallback_char_w(cfg)) {
        return 0;
    }
    if (rt->cache_fallback_char_h != textoverlay_resolve_fallback_char_h(cfg)) {
        return 0;
    }

    if (measure_mode == TEXTOVERLAY_MEASURE_MODE_BACKEND) {
        if (!backend) {
            return 0;
        }
        if (rt->cache_measure_text != backend->measure_text) {
            return 0;
        }
        if (rt->cache_backend_user_data != backend->user_data) {
            return 0;
        }
    }
#if TEXTOVERLAY_ENABLE_GLYPH_LUT
    if (measure_mode == TEXTOVERLAY_MEASURE_MODE_LUT &&
        rt->cache_glyph_width_lut != cfg->glyph_width_lut) {
        return 0;
    }
#endif
    return 1;
}

static void textoverlay_runtime_cache_build(
    TextOverlayRuntime *rt,
    const TextOverlayBackend *backend,
    const TextOverlayConfig *cfg,
    int measure_mode
)
{
    const char *p;
    int max_w;
    int total_h;
    int line_count;
    int line_spacing;
    unsigned long start_off;

    if (!rt) {
        return;
    }

    textoverlay_runtime_invalidate_cache(rt);
    rt->cache_mode = measure_mode;
    rt->cache_size = textoverlay_resolve_size(cfg);
    rt->cache_line_spacing = textoverlay_resolve_line_spacing(cfg);
    rt->cache_fallback_char_w = textoverlay_resolve_fallback_char_w(cfg);
    rt->cache_fallback_char_h = textoverlay_resolve_fallback_char_h(cfg);
    rt->cache_text = rt->text;
    rt->cache_backend_user_data = backend ? backend->user_data : 0;
    rt->cache_measure_text = backend ? backend->measure_text : 0;
#if TEXTOVERLAY_ENABLE_GLYPH_LUT
    rt->cache_glyph_width_lut = 0;
    if (measure_mode == TEXTOVERLAY_MEASURE_MODE_LUT && cfg) {
        rt->cache_glyph_width_lut = cfg->glyph_width_lut;
    }
#endif

    if (!rt->text || rt->text[0] == '\0') {
        rt->cache_valid = 1;
        rt->cache_lines_complete = 1;
        return;
    }

    max_w = 0;
    total_h = 0;
    line_count = 0;
    line_spacing = rt->cache_line_spacing;
    p = rt->text;
    start_off = 0UL;
#if TEXTOVERLAY_CACHE_MAX_LINES > 0
    rt->cache_lines_complete = 1;
#else
    rt->cache_lines_complete = 0;
#endif

    for (;;) {
        const char *line_start;
        int len;
        int line_w;
        int line_h;

        line_start = p;
        len = 0;
        while (p[len] != '\0' && p[len] != '\n') {
            ++len;
        }

        line_w = 0;
        line_h = 0;
        textoverlay_measure_line_mode(
            backend,
            line_start,
            len,
            cfg,
            measure_mode,
            &line_w,
            &line_h
        );

        if (line_w > max_w) {
            max_w = line_w;
        }
        if (line_count > 0) {
            total_h += line_spacing;
        }
        total_h += line_h;

#if TEXTOVERLAY_CACHE_MAX_LINES > 0
        if (line_count < TEXTOVERLAY_CACHE_MAX_LINES) {
            if (rt->cache_lines_complete &&
                textoverlay_cache_line_fits(start_off, len, line_w, line_h)) {
                rt->cache_lines[line_count].start_off = (unsigned short)start_off;
                rt->cache_lines[line_count].len = (unsigned short)len;
                rt->cache_lines[line_count].w = (unsigned short)line_w;
                rt->cache_lines[line_count].h = (unsigned short)line_h;
            } else {
                rt->cache_lines_complete = 0;
            }
        } else {
            rt->cache_lines_complete = 0;
        }
#else
        rt->cache_lines_complete = 0;
#endif

        ++line_count;
        p += len;
        start_off += (unsigned long)len;

        if (*p == '\n') {
            ++p;
            ++start_off;
            if (*p == '\0') {
                line_w = 0;
                line_h = 0;
                textoverlay_measure_line_mode(
                    backend,
                    p,
                    0,
                    cfg,
                    measure_mode,
                    &line_w,
                    &line_h
                );

                if (line_w > max_w) {
                    max_w = line_w;
                }
                total_h += line_spacing;
                total_h += line_h;

#if TEXTOVERLAY_CACHE_MAX_LINES > 0
                if (line_count < TEXTOVERLAY_CACHE_MAX_LINES) {
                    if (rt->cache_lines_complete &&
                        textoverlay_cache_line_fits(start_off, 0, line_w, line_h)) {
                        rt->cache_lines[line_count].start_off = (unsigned short)start_off;
                        rt->cache_lines[line_count].len = 0;
                        rt->cache_lines[line_count].w = (unsigned short)line_w;
                        rt->cache_lines[line_count].h = (unsigned short)line_h;
                    } else {
                        rt->cache_lines_complete = 0;
                    }
                } else {
                    rt->cache_lines_complete = 0;
                }
#else
                rt->cache_lines_complete = 0;
#endif

                ++line_count;
                break;
            }
            continue;
        }
        break;
    }

    rt->cache_line_count = line_count;
    rt->cache_block_w = max_w;
    rt->cache_block_h = total_h;
    rt->cache_valid = 1;
}

static int textoverlay_runtime_cache_prepare(
    TextOverlayRuntime *rt,
    const TextOverlayBackend *backend,
    const TextOverlayConfig *cfg,
    int measure_mode
)
{
    if (!textoverlay_resolve_use_runtime_cache(cfg)) {
        return 0;
    }
    if (!rt) {
        return 0;
    }
    if (!textoverlay_runtime_cache_matches(rt, backend, cfg, measure_mode)) {
        textoverlay_runtime_cache_build(rt, backend, cfg, measure_mode);
    }
    return rt->cache_valid;
}

static int textoverlay_runtime_cache_get_line(
    const TextOverlayRuntime *rt,
    int line_index,
    const char **out_start,
    int *out_len,
    int *out_w,
    int *out_h
)
{
#if TEXTOVERLAY_CACHE_MAX_LINES > 0
    const TextOverlayCacheLine *line;

    if (!rt || !rt->cache_valid || !rt->cache_lines_complete) {
        return 0;
    }
    if (line_index < 0 || line_index >= rt->cache_line_count) {
        return 0;
    }
    if (line_index >= TEXTOVERLAY_CACHE_MAX_LINES) {
        return 0;
    }

    line = &rt->cache_lines[line_index];
    if (out_start) {
        *out_start = rt->cache_text + line->start_off;
    }
    if (out_len) {
        *out_len = (int)line->len;
    }
    if (out_w) {
        *out_w = (int)line->w;
    }
    if (out_h) {
        *out_h = (int)line->h;
    }
    return 1;
#else
    (void)rt;
    (void)line_index;
    (void)out_start;
    (void)out_len;
    (void)out_w;
    (void)out_h;
    return 0;
#endif
}
#endif

static void textoverlay_draw_simple_stream(
    const TextOverlayBackend *backend,
    const TextOverlayRuntime *rt,
    const TextOverlayConfig *cfg,
    int measure_mode
)
{
    const char *p;
    int size;
    int pad;
    int line_spacing;
    int margin_x;
    int margin_y;
    int text_x;
    int text_y;
    int line_h;

    size = textoverlay_resolve_size(cfg);
    pad = textoverlay_resolve_pad(cfg);
    line_spacing = textoverlay_resolve_line_spacing(cfg);
    margin_x = textoverlay_resolve_margin_x(cfg);
    margin_y = textoverlay_resolve_margin_y(cfg);
    line_h = textoverlay_resolve_fallback_char_h(cfg);

    if (!textoverlay_mode_has_constant_line_height(measure_mode)) {
        return;
    }

    text_x = margin_x + cfg->offset.x + pad;
    text_y = margin_y + cfg->offset.y + pad;
    p = rt->text;

    for (;;) {
        const char *line_start;
        int len;

        line_start = p;
        len = 0;
        while (p[len] != '\0' && p[len] != '\n') {
            ++len;
        }

        if (len > 0) {
            backend->draw_text(
                backend->user_data,
                line_start,
                len,
                text_x,
                text_y,
                size,
                cfg->text_color
            );
        }

        text_y += line_h;
        p += len;

        if (*p == '\n') {
            ++p;
            if (*p != '\0') {
                text_y += line_spacing;
                continue;
            }
        }
        break;
    }
}

#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
static void textoverlay_draw_cached_lines(
    const TextOverlayBackend *backend,
    const TextOverlayRuntime *rt,
    const TextOverlayConfig *cfg,
    int text_x,
    int text_y,
    int block_w,
    TextOverlayAlignH text_align,
    int line_spacing
)
{
    int i;
    int size;

    if (!rt || !rt->cache_valid || !rt->cache_lines_complete) {
        return;
    }

    size = textoverlay_resolve_size(cfg);
    for (i = 0; i < rt->cache_line_count; ++i) {
        const char *line_start;
        int len;
        int line_w;
        int line_h;
        int draw_x;

        if (!textoverlay_runtime_cache_get_line(
                rt,
                i,
                &line_start,
                &len,
                &line_w,
                &line_h)) {
            return;
        }

        if (text_align == TEXT_OVERLAY_ALIGN_RIGHT) {
            draw_x = text_x + (block_w - line_w);
        } else if (text_align == TEXT_OVERLAY_ALIGN_CENTER) {
            draw_x = text_x + ((block_w - line_w) / 2);
        } else {
            draw_x = text_x;
        }

        if (len > 0) {
            backend->draw_text(
                backend->user_data,
                line_start,
                len,
                draw_x,
                text_y,
                size,
                cfg->text_color
            );
        }

        text_y += line_h;
        if (i + 1 < rt->cache_line_count) {
            text_y += line_spacing;
        }
    }
}
#endif

static void textoverlay_draw_box(
    const TextOverlayBackend *backend,
    const TextOverlayConfig *cfg,
    int bg_x,
    int bg_y,
    int bg_w,
    int bg_h
)
{
#if TEXTOVERLAY_ENABLE_BOX
    int sx;
    int sy;

    if (!backend || !cfg) {
        return;
    }
    if (!cfg->draw_box || !backend->draw_filled_rect) {
        return;
    }
    if (bg_w <= 0 || bg_h <= 0) {
        return;
    }

    if (cfg->shadow_offset.x != 0 || cfg->shadow_offset.y != 0) {
        sx = bg_x + cfg->shadow_offset.x;
        sy = bg_y + cfg->shadow_offset.y;

        backend->draw_filled_rect(
            backend->user_data,
            sx,
            sy,
            bg_w,
            bg_h,
            cfg->shadow_color
        );
    }

    backend->draw_filled_rect(
        backend->user_data,
        bg_x,
        bg_y,
        bg_w,
        bg_h,
        cfg->bg_color
    );
#else
    (void)backend;
    (void)cfg;
    (void)bg_x;
    (void)bg_y;
    (void)bg_w;
    (void)bg_h;
#endif
}

#if TEXTOVERLAY_ENABLE_SYSTEM
static int textoverlay_system_handle_is_valid(
    const TextOverlaySystem *sys,
    int handle
)
{
    if (!sys || !sys->instances) {
        return 0;
    }
    if (handle < 0 || handle >= sys->max_instances) {
        return 0;
    }
    if (!sys->instances[handle].in_use) {
        return 0;
    }
    return 1;
}
#endif

/* ---------------------------------------------------------------------- */
/* API pública                                                            */
/* ---------------------------------------------------------------------- */

void textoverlay_config_default(TextOverlayConfig *cfg)
{
    if (!cfg) {
        return;
    }

    cfg->enabled = 1;
    cfg->size = TEXTOVERLAY_DEFAULT_SIZE;
    cfg->pad = TEXTOVERLAY_DEFAULT_PAD;
    cfg->line_spacing = 0;

    cfg->pos = TEXT_OVERLAY_POS_TOP;
    cfg->align_h = TEXT_OVERLAY_ALIGN_CENTER;
    cfg->text_align_h = TEXT_OVERLAY_ALIGN_INHERIT;

    cfg->offset.x = 0;
    cfg->offset.y = 0;

    cfg->screen_margin_x = 0;
    cfg->screen_margin_y = 0;
    cfg->clamp_to_viewport = 0;

    cfg->draw_box = 0;
    cfg->shadow_offset.x = 1;
    cfg->shadow_offset.y = 1;

    cfg->bg_color.r = 40;
    cfg->bg_color.g = 40;
    cfg->bg_color.b = 40;
    cfg->bg_color.a = 200;

    cfg->shadow_color.r = 0;
    cfg->shadow_color.g = 0;
    cfg->shadow_color.b = 0;
    cfg->shadow_color.a = 180;

    cfg->text_color.r = 255;
    cfg->text_color.g = 255;
    cfg->text_color.b = 255;
    cfg->text_color.a = 255;

    cfg->fallback_char_w = TEXTOVERLAY_DEFAULT_CHAR;
    cfg->fallback_char_h = TEXTOVERLAY_DEFAULT_CHAR;
    cfg->use_fallback_metrics = 0;
#if TEXTOVERLAY_ENABLE_GLYPH_LUT
    cfg->use_glyph_width_lut = 0;
    cfg->glyph_width_lut = 0;
#endif
#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
    cfg->use_runtime_cache = 0;
#endif
}

void textoverlay_runtime_init(TextOverlayRuntime *rt)
{
    if (!rt) {
        return;
    }
    rt->text = 0;
    rt->start_ms = 0;
    rt->duration_ms = 0;
#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
    textoverlay_runtime_invalidate_cache(rt);
#endif
}

void textoverlay_show(
    TextOverlayRuntime *rt,
    const char *text,
    TextOverlayTimeMs now_ms,
    TextOverlayTimeMs duration_ms
)
{
    if (!rt) {
        return;
    }

    rt->text = text;
    rt->start_ms = now_ms;
    rt->duration_ms = duration_ms;
#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
    textoverlay_runtime_invalidate_cache(rt);
#endif
}

void textoverlay_clear(TextOverlayRuntime *rt)
{
    if (!rt) {
        return;
    }
    rt->text = 0;
    rt->start_ms = 0;
    rt->duration_ms = 0;
#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
    textoverlay_runtime_invalidate_cache(rt);
#endif
}

int textoverlay_is_active(
    const TextOverlayRuntime *rt,
    TextOverlayTimeMs now_ms
)
{
    TextOverlayTimeMs elapsed;

    if (!rt || !rt->text || rt->text[0] == '\0') {
        return 0;
    }
    if (rt->duration_ms == 0) {
        return 1;
    }

    elapsed = now_ms - rt->start_ms;
    return (elapsed < rt->duration_ms) ? 1 : 0;
}

void textoverlay_measure_block(
    const TextOverlayBackend *backend,
    const char *text,
    const TextOverlayConfig *cfg,
    int *out_block_w,
    int *out_block_h
)
{
    textoverlay_measure_block_internal(
        backend,
        text,
        cfg,
        1,
        1,
        out_block_w,
        out_block_h
    );
}

void textoverlay_draw(
    const TextOverlayBackend *backend,
    TextOverlayRuntime *rt,
    int width,
    int height,
    const TextOverlayConfig *cfg,
    TextOverlayTimeMs now_ms
)
{
    const char *p;
    int size;
    int pad;
    int line_spacing;
    int margin_x;
    int margin_y;
    int clamp_to_viewport;
    int draw_box;
    TextOverlayPos pos;
    TextOverlayAlignH block_align;
    TextOverlayAlignH text_align;
    int measure_mode;
#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
    int use_cache;
#endif
    int need_block_w;
    int need_block_h;
    int need_line_w;
    int block_w;
    int block_h;
    int total_w;
    int total_h;
    int bg_x;
    int bg_y;
    int text_x;
    int text_y;

    if (!backend || !backend->draw_text || !rt || !cfg) {
        return;
    }
    if (!cfg->enabled) {
        return;
    }
    if (width <= 0 || height <= 0) {
        return;
    }
    if (!textoverlay_is_active(rt, now_ms)) {
        return;
    }

    measure_mode = textoverlay_measure_mode(backend, cfg);
#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
    use_cache = textoverlay_runtime_cache_prepare(rt, backend, cfg, measure_mode);
#endif

    if (textoverlay_can_use_simple_layout(cfg)) {
#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
        if (use_cache && rt->cache_lines_complete) {
            textoverlay_draw_cached_lines(
                backend,
                rt,
                cfg,
                textoverlay_resolve_margin_x(cfg) + cfg->offset.x +
                    textoverlay_resolve_pad(cfg),
                textoverlay_resolve_margin_y(cfg) + cfg->offset.y +
                    textoverlay_resolve_pad(cfg),
                0,
                TEXT_OVERLAY_ALIGN_LEFT,
                textoverlay_resolve_line_spacing(cfg)
            );
            return;
        }
#endif
        if (textoverlay_mode_has_constant_line_height(measure_mode)) {
            textoverlay_draw_simple_stream(backend, rt, cfg, measure_mode);
            return;
        }
    }

    size = textoverlay_resolve_size(cfg);
    pad = textoverlay_resolve_pad(cfg);
    line_spacing = textoverlay_resolve_line_spacing(cfg);
    margin_x = textoverlay_resolve_margin_x(cfg);
    margin_y = textoverlay_resolve_margin_y(cfg);
#if TEXTOVERLAY_ENABLE_CLAMP
    clamp_to_viewport = cfg->clamp_to_viewport ? 1 : 0;
#else
    clamp_to_viewport = 0;
#endif
#if TEXTOVERLAY_ENABLE_BOX
    draw_box = cfg->draw_box ? 1 : 0;
#else
    draw_box = 0;
#endif
    pos = textoverlay_resolve_pos(cfg);
    block_align = textoverlay_resolve_block_align(cfg);
    text_align = textoverlay_resolve_text_align(cfg);

    need_block_w = (draw_box || clamp_to_viewport ||
                    block_align != TEXT_OVERLAY_ALIGN_LEFT ||
                    text_align != TEXT_OVERLAY_ALIGN_LEFT);
    need_block_h = (draw_box || clamp_to_viewport ||
                    pos != TEXT_OVERLAY_POS_TOP);

    block_w = 0;
    block_h = 0;
#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
    if (use_cache) {
        if (need_block_w) {
            block_w = rt->cache_block_w;
        }
        if (need_block_h) {
            block_h = rt->cache_block_h;
        }
    } else
#endif
    if (need_block_w || need_block_h) {
        textoverlay_measure_block_internal(
            backend,
            rt->text,
            cfg,
            need_block_w,
            need_block_h,
            &block_w,
            &block_h
        );
    }

    total_w = block_w + (pad * 2);
    total_h = block_h + (pad * 2);

    if (block_align == TEXT_OVERLAY_ALIGN_LEFT) {
        bg_x = margin_x;
    } else if (block_align == TEXT_OVERLAY_ALIGN_RIGHT) {
        bg_x = width - total_w - margin_x;
    } else {
        bg_x = (width - total_w) / 2;
    }

    if (pos == TEXT_OVERLAY_POS_TOP) {
        bg_y = margin_y;
    } else if (pos == TEXT_OVERLAY_POS_BOTTOM) {
        bg_y = height - total_h - margin_y;
    } else {
        bg_y = (height - total_h) / 2;
    }

    bg_x += cfg->offset.x;
    bg_y += cfg->offset.y;

#if TEXTOVERLAY_ENABLE_CLAMP
    if (clamp_to_viewport) {
        bg_x = textoverlay_clamp_value(
            bg_x,
            margin_x,
            width - total_w - margin_x
        );
        bg_y = textoverlay_clamp_value(
            bg_y,
            margin_y,
            height - total_h - margin_y
        );
    }
#endif

    textoverlay_draw_box(
        backend,
        cfg,
        bg_x,
        bg_y,
        total_w,
        total_h
    );

    text_x = bg_x + pad;
    text_y = bg_y + pad;
    need_line_w = (text_align != TEXT_OVERLAY_ALIGN_LEFT);

#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
    if (use_cache && rt->cache_lines_complete) {
        textoverlay_draw_cached_lines(
            backend,
            rt,
            cfg,
            text_x,
            text_y,
            block_w,
            text_align,
            line_spacing
        );
        return;
    }
#endif

    p = rt->text;
    for (;;) {
        const char *line_start;
        int len;
        int line_w;
        int line_h;
        int draw_x;

        line_start = p;
        len = 0;
        while (p[len] != '\0' && p[len] != '\n') {
            ++len;
        }

        line_w = 0;
        line_h = 0;
        textoverlay_measure_line_mode(
            backend,
            line_start,
            len,
            cfg,
            measure_mode,
            need_line_w ? &line_w : 0,
            &line_h
        );

        if (text_align == TEXT_OVERLAY_ALIGN_RIGHT) {
            draw_x = text_x + (block_w - line_w);
        } else if (text_align == TEXT_OVERLAY_ALIGN_CENTER) {
            draw_x = text_x + ((block_w - line_w) / 2);
        } else {
            draw_x = text_x;
        }

        if (len > 0) {
            backend->draw_text(
                backend->user_data,
                line_start,
                len,
                draw_x,
                text_y,
                size,
                cfg->text_color
            );
        }

        text_y += line_h;
        p += len;

        if (*p == '\n') {
            ++p;
            if (*p != '\0') {
                text_y += line_spacing;
                continue;
            }

            text_y += line_spacing;
            textoverlay_measure_line_mode(
                backend,
                p,
                0,
                cfg,
                measure_mode,
                0,
                &line_h
            );
            text_y += line_h;
        }
        break;
    }
}

#if TEXTOVERLAY_ENABLE_SYSTEM
/* ---------------------------------------------------------------------- */
/* Sistema opcional                                                       */
/* ---------------------------------------------------------------------- */

void textoverlay_system_init(
    TextOverlaySystem *sys,
    TextOverlayInstance *instances,
    int max_instances
)
{
    int i;

    if (!sys) {
        return;
    }

    sys->instances = 0;
    sys->max_instances = 0;
    sys->next_alloc_hint = 0;

    if (!instances || max_instances <= 0) {
        return;
    }

    sys->instances = instances;
    sys->max_instances = max_instances;

    for (i = 0; i < max_instances; ++i) {
        sys->instances[i].in_use = 0;
        textoverlay_runtime_init(&sys->instances[i].rt);
        textoverlay_config_default(&sys->instances[i].cfg);
    }
}

int textoverlay_system_alloc(TextOverlaySystem *sys)
{
    int count;
    int idx;
    int handle;

    if (!sys || !sys->instances || sys->max_instances <= 0) {
        return TEXTOVERLAY_INVALID_HANDLE;
    }

    idx = sys->next_alloc_hint;
    if (idx < 0 || idx >= sys->max_instances) {
        idx = 0;
    }

    for (count = 0; count < sys->max_instances; ++count) {
        if (!sys->instances[idx].in_use) {
            handle = idx;
            sys->instances[handle].in_use = 1;
            textoverlay_runtime_init(&sys->instances[handle].rt);
            textoverlay_config_default(&sys->instances[handle].cfg);

            ++idx;
            if (idx >= sys->max_instances) {
                idx = 0;
            }
            sys->next_alloc_hint = idx;
            return handle;
        }

        ++idx;
        if (idx >= sys->max_instances) {
            idx = 0;
        }
    }

    return TEXTOVERLAY_INVALID_HANDLE;
}

void textoverlay_system_free(
    TextOverlaySystem *sys,
    int handle
)
{
    if (!textoverlay_system_handle_is_valid(sys, handle)) {
        return;
    }

    sys->instances[handle].in_use = 0;
    textoverlay_runtime_init(&sys->instances[handle].rt);
    textoverlay_config_default(&sys->instances[handle].cfg);

    if (sys->next_alloc_hint < 0 || handle < sys->next_alloc_hint) {
        sys->next_alloc_hint = handle;
    }
}

TextOverlayConfig *textoverlay_system_get_config(
    TextOverlaySystem *sys,
    int handle
)
{
    if (!textoverlay_system_handle_is_valid(sys, handle)) {
        return 0;
    }
    return &sys->instances[handle].cfg;
}

TextOverlayRuntime *textoverlay_system_get_runtime(
    TextOverlaySystem *sys,
    int handle
)
{
    if (!textoverlay_system_handle_is_valid(sys, handle)) {
        return 0;
    }
    return &sys->instances[handle].rt;
}

int textoverlay_system_show_text(
    TextOverlaySystem *sys,
    int handle,
    const char *text,
    TextOverlayTimeMs now_ms,
    TextOverlayTimeMs duration_ms
)
{
    TextOverlayRuntime *rt;

    rt = textoverlay_system_get_runtime(sys, handle);
    if (!rt) {
        return -1;
    }

    textoverlay_show(rt, text, now_ms, duration_ms);
    return 0;
}

int textoverlay_system_clear(
    TextOverlaySystem *sys,
    int handle
)
{
    TextOverlayRuntime *rt;

    rt = textoverlay_system_get_runtime(sys, handle);
    if (!rt) {
        return -1;
    }

    textoverlay_clear(rt);
    return 0;
}

void textoverlay_system_clear_all(TextOverlaySystem *sys)
{
    int i;

    if (!sys || !sys->instances) {
        return;
    }

    for (i = 0; i < sys->max_instances; ++i) {
        sys->instances[i].in_use = 0;
        textoverlay_runtime_init(&sys->instances[i].rt);
        textoverlay_config_default(&sys->instances[i].cfg);
    }
    sys->next_alloc_hint = 0;
}

void textoverlay_system_draw(
    const TextOverlayBackend *backend,
    TextOverlaySystem *sys,
    int width,
    int height,
    TextOverlayTimeMs now_ms
)
{
    int i;

    if (!backend || !backend->draw_text || !sys || !sys->instances) {
        return;
    }

    for (i = 0; i < sys->max_instances; ++i) {
        TextOverlayInstance *inst;

        inst = &sys->instances[i];
        if (!inst->in_use) {
            continue;
        }

        textoverlay_draw(
            backend,
            &inst->rt,
            width,
            height,
            &inst->cfg,
            now_ms
        );
    }
}
#endif
