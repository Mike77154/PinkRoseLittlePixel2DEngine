#include "gbar89.h"

#include <limits.h>
#include <stdio.h>

#define GBAR89_CMD_RECT       1
#define GBAR89_CMD_LINE       2
#define GBAR89_CMD_SPRITE     3
#define GBAR89_CMD_TRIANGLES  4
#define GBAR89_CMD_PUSH_CLIP  5
#define GBAR89_CMD_POP_CLIP   6
#define GBAR89_CMD_TEXT       7

static long gbar89_next_task_id = 1L;

static int gbar89_is_direction_valid(int direction)
{
    if (direction < GBAR89_DIR_LEFT_TO_RIGHT) {
        return 0;
    }
    if (direction > GBAR89_DIR_OUTSIDE_IN) {
        return 0;
    }
    return 1;
}

static int gbar89_is_state_valid(int state)
{
    if (state < GBAR89_STATE_NORMAL) {
        return 0;
    }
    if (state > GBAR89_STATE_CUSTOM) {
        return 0;
    }
    return 1;
}

static int gbar89_is_mode_valid(int mode)
{
    if (mode < GBAR89_MODE_NORMAL) {
        return 0;
    }
    if (mode > GBAR89_MODE_SYMMETRICAL) {
        return 0;
    }
    return 1;
}

static int gbar89_is_label_mode_valid(int mode)
{
    if (mode < GBAR89_LABEL_NONE) {
        return 0;
    }
    if (mode > GBAR89_LABEL_CUSTOM) {
        return 0;
    }
    return 1;
}

static int gbar89_is_label_anchor_valid(int anchor)
{
    if (anchor < GBAR89_LABEL_ANCHOR_LEFT) {
        return 0;
    }
    if (anchor > GBAR89_LABEL_ANCHOR_OUTSIDE_RIGHT) {
        return 0;
    }
    return 1;
}

static void gbar89_copy_string(char *dst, int dst_size, const char *src)
{
    int i;

    if (dst == 0 || dst_size <= 0) {
        return;
    }
    if (src == 0) {
        dst[0] = '\0';
        return;
    }
    i = 0;
    while (i + 1 < dst_size && src[i] != '\0') {
        dst[i] = src[i];
        i += 1;
    }
    dst[i] = '\0';
}

static int gbar89_string_length(const char *s)
{
    int n;

    if (s == 0) {
        return 0;
    }
    n = 0;
    while (s[n] != '\0') {
        n += 1;
    }
    return n;
}

static int gbar89_append_char(char *out, int out_size, int *pos, char c)
{
    if (out == 0 || pos == 0 || out_size <= 0) {
        return GBAR89_FORMAT_TRUNCATED;
    }
    if (*pos + 1 >= out_size) {
        out[out_size - 1] = '\0';
        return GBAR89_FORMAT_TRUNCATED;
    }
    out[*pos] = c;
    *pos += 1;
    out[*pos] = '\0';
    return GBAR89_FORMAT_OK;
}

static int gbar89_append_string(char *out, int out_size, int *pos,
                                const char *text)
{
    int ok;
    int i;

    if (text == 0) {
        return GBAR89_FORMAT_OK;
    }
    ok = GBAR89_FORMAT_OK;
    i = 0;
    while (text[i] != '\0') {
        if (gbar89_append_char(out, out_size, pos, text[i]) ==
            GBAR89_FORMAT_TRUNCATED) {
            ok = GBAR89_FORMAT_TRUNCATED;
            break;
        }
        i += 1;
    }
    return ok;
}

static long gbar89_scale_floor_no_overflow(long num, long den, long scale,
                                           long *out_remainder)
{
    long result;
    long rem;
    long i;

    if (out_remainder != 0) {
        *out_remainder = 0L;
    }
    if (num <= 0L || den <= 0L || scale <= 0L) {
        return 0L;
    }
    if (num > den) {
        long q;
        long r;
        q = num / den;
        r = num % den;
        if (q > LONG_MAX / scale) {
            if (out_remainder != 0) {
                *out_remainder = 0L;
            }
            return LONG_MAX;
        }
        result = q * scale;
        rem = 0L;
        for (i = 0L; i < scale; ++i) {
            if (rem >= den - r) {
                rem = rem - (den - r);
                if (result < LONG_MAX) {
                    result += 1L;
                }
            } else {
                rem += r;
            }
        }
        if (out_remainder != 0) {
            *out_remainder = rem;
        }
        return result;
    }

    result = 0L;
    rem = 0L;
    for (i = 0L; i < scale; ++i) {
        if (rem >= den - num) {
            rem = rem - (den - num);
            result += 1L;
        } else {
            rem += num;
        }
    }
    if (out_remainder != 0) {
        *out_remainder = rem;
    }
    return result;
}

static long gbar89_mul_div_round_clamped(long num, long mul, long den,
                                         long max_value)
{
    long rem;
    long result;

    if (num <= 0L || mul <= 0L || den <= 0L) {
        return 0L;
    }
    if (max_value <= 0L) {
        return 0L;
    }
    result = gbar89_scale_floor_no_overflow(num, den, mul, &rem);
    if (result > max_value) {
        return max_value;
    }
    if (rem > 0L && rem >= den - rem) {
        if (result < max_value) {
            result += 1L;
        }
    }
    return result;
}

static int gbar89_rect_is_empty(GBar89_Rect r)
{
    if (r.w <= 0 || r.h <= 0) {
        return 1;
    }
    return 0;
}

static GBar89_Rect gbar89_intersect_rect(GBar89_Rect a, GBar89_Rect b)
{
    GBar89_Rect r;
    int ax2;
    int ay2;
    int bx2;
    int by2;
    int rx2;
    int ry2;

    ax2 = a.x + a.w;
    ay2 = a.y + a.h;
    bx2 = b.x + b.w;
    by2 = b.y + b.h;
    r.x = a.x > b.x ? a.x : b.x;
    r.y = a.y > b.y ? a.y : b.y;
    rx2 = ax2 < bx2 ? ax2 : bx2;
    ry2 = ay2 < by2 ? ay2 : by2;
    r.w = rx2 - r.x;
    r.h = ry2 - r.y;
    if (r.w < 0) {
        r.w = 0;
    }
    if (r.h < 0) {
        r.h = 0;
    }
    return r;
}

static void gbar89_ops_rect(const GBar89_RenderOps *ops,
                            int x, int y, int w, int h,
                            unsigned long rgba)
{
    if (ops == 0) {
        return;
    }
    if (ops->draw_rect == 0) {
        return;
    }
    if (w <= 0 || h <= 0) {
        return;
    }
    ops->draw_rect(ops->user, x, y, w, h, rgba);
}

static void gbar89_ops_line(const GBar89_RenderOps *ops,
                            int x1, int y1, int x2, int y2,
                            unsigned long rgba)
{
    if (ops == 0) {
        return;
    }
    if (ops->draw_line != 0) {
        ops->draw_line(ops->user, x1, y1, x2, y2, rgba);
    } else {
        int x;
        int y;
        int w;
        int h;

        x = x1 < x2 ? x1 : x2;
        y = y1 < y2 ? y1 : y2;
        w = x1 < x2 ? x2 - x1 + 1 : x1 - x2 + 1;
        h = y1 < y2 ? y2 - y1 + 1 : y1 - y2 + 1;
        if (w < 1) {
            w = 1;
        }
        if (h < 1) {
            h = 1;
        }
        gbar89_ops_rect(ops, x, y, w, h, rgba);
    }
}

static void gbar89_ops_push_clip(const GBar89_RenderOps *ops,
                                 GBar89_Rect r)
{
    if (ops == 0) {
        return;
    }
    if (ops->push_clip == 0) {
        return;
    }
    if (gbar89_rect_is_empty(r) != 0) {
        return;
    }
    ops->push_clip(ops->user, r.x, r.y, r.w, r.h);
}

static void gbar89_ops_pop_clip(const GBar89_RenderOps *ops)
{
    if (ops == 0) {
        return;
    }
    if (ops->pop_clip == 0) {
        return;
    }
    ops->pop_clip(ops->user);
}

static void gbar89_ops_text(const GBar89_RenderOps *ops,
                             int x, int y, const char *text,
                             unsigned long rgba)
{
    if (ops == 0) {
        return;
    }
    if (ops->draw_text == 0) {
        return;
    }
    if (text == 0 || text[0] == '\0') {
        return;
    }
    ops->draw_text(ops->user, x, y, text, rgba);
}

static int gbar89_ops_measure_text(const GBar89_RenderOps *ops,
                                   const char *text, int *w, int *h)
{
    if (w != 0) {
        *w = 0;
    }
    if (h != 0) {
        *h = 0;
    }
    if (ops == 0 || ops->measure_text == 0) {
        return 0;
    }
    if (text == 0) {
        return 0;
    }
    return ops->measure_text(ops->user, text, w, h);
}

long gbar89_clamp_long(long value, long low, long high)
{
    long tmp;

    if (low > high) {
        tmp = low;
        low = high;
        high = tmp;
    }
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

long gbar89_clamp_value(const GBar89_Meter *m, long value)
{
    if (m == 0) {
        return value;
    }
    return gbar89_clamp_long(value, m->min_value, m->max_value);
}

long gbar89_percent1000(long value, long min_value, long max_value)
{
    long den;
    long num;
    long result;

    if (min_value > max_value) {
        long tmp;
        tmp = min_value;
        min_value = max_value;
        max_value = tmp;
    }
    if (min_value == max_value) {
        return 0L;
    }
    value = gbar89_clamp_long(value, min_value, max_value);
    den = max_value - min_value;
    num = value - min_value;
    if (den <= 0L) {
        return 0L;
    }
    result = gbar89_mul_div_round_clamped(num, 1000L, den, 1000L);
    return gbar89_clamp_long(result, 0L, 1000L);
}

int gbar89_auto_state_for_value(long value, long min_value, long max_value)
{
    long p;

    p = gbar89_percent1000(value, min_value, max_value);
    if (p <= 150L) {
        return GBAR89_STATE_DANGER;
    }
    if (p <= 350L) {
        return GBAR89_STATE_CAUTION;
    }
    return GBAR89_STATE_FINE;
}

void gbar89_init_style(GBar89_Style *s)
{
    if (s == 0) {
        return;
    }

    s->border_size = 1;
    s->marker_size = 1;
    s->pip_size = 4;
    s->cap_size = 2;
    s->segment_gap = 2;
    s->label_padding = 3;
    s->label_shadow_offset = 1;

    s->padding_left = 2;
    s->padding_top = 2;
    s->padding_right = 2;
    s->padding_bottom = 2;

    s->background_color = GBAR89_RGBA(10, 14, 20, 255);
    s->track_color = GBAR89_RGBA(24, 33, 42, 255);
    s->border_color = GBAR89_RGBA(86, 104, 122, 255);
    s->fill_color = GBAR89_RGBA(88, 190, 104, 255);
    s->fill_high_color = GBAR89_RGBA(88, 190, 104, 255);
    s->fill_mid_color = GBAR89_RGBA(229, 190, 74, 255);
    s->fill_low_color = GBAR89_RGBA(224, 76, 64, 255);
    s->poison_color = GBAR89_RGBA(158, 93, 214, 255);
    s->frozen_color = GBAR89_RGBA(93, 187, 225, 255);
    s->burning_color = GBAR89_RGBA(242, 120, 49, 255);
    s->shielded_color = GBAR89_RGBA(68, 160, 230, 255);
    s->custom_color = GBAR89_RGBA(235, 96, 184, 255);
    s->lag_color = GBAR89_RGBA(235, 222, 118, 255);
    s->overlay_color = GBAR89_RGBA(70, 144, 226, 255);
    s->marker_color = GBAR89_RGBA(235, 241, 247, 255);
    s->pattern_color = GBAR89_RGBA(255, 255, 255, 55);
    s->pip_color = GBAR89_RGBA(235, 241, 247, 255);
    s->cap_color = GBAR89_RGBA(255, 255, 255, 255);
    s->label_color = GBAR89_RGBA(245, 248, 255, 255);
    s->label_shadow_color = GBAR89_RGBA(0, 0, 0, 165);
    s->finished_color = GBAR89_RGBA(106, 222, 124, 255);
    s->pulse_color = GBAR89_RGBA(120, 180, 255, 210);
}

void gbar89_apply_style_theme(GBar89_Style *s, int theme_id)
{
    if (s == 0) {
        return;
    }
    if (theme_id == GBAR89_THEME_DEFAULT) {
        gbar89_init_style(s);
        return;
    }
    if (theme_id == GBAR89_THEME_HEALTH) {
        s->fill_color = GBAR89_RGBA(88, 190, 104, 255);
        s->fill_high_color = s->fill_color;
        s->fill_mid_color = GBAR89_RGBA(229, 190, 74, 255);
        s->fill_low_color = GBAR89_RGBA(224, 76, 64, 255);
        s->lag_color = GBAR89_RGBA(235, 222, 118, 255);
        s->border_color = GBAR89_RGBA(120, 142, 160, 255);
        return;
    }
    if (theme_id == GBAR89_THEME_PROGRESS) {
        s->fill_color = GBAR89_RGBA(65, 144, 230, 255);
        s->fill_high_color = s->fill_color;
        s->fill_mid_color = s->fill_color;
        s->fill_low_color = s->fill_color;
        s->pulse_color = GBAR89_RGBA(100, 180, 255, 210);
        s->finished_color = GBAR89_RGBA(106, 222, 124, 255);
        s->pattern_color = GBAR89_RGBA(255, 255, 255, 48);
        return;
    }
    if (theme_id == GBAR89_THEME_TERMINAL) {
        s->background_color = GBAR89_RGBA(0, 0, 0, 255);
        s->track_color = GBAR89_RGBA(20, 20, 20, 255);
        s->border_color = GBAR89_RGBA(80, 80, 80, 255);
        s->fill_color = GBAR89_RGBA(180, 230, 180, 255);
        s->fill_high_color = s->fill_color;
        s->fill_mid_color = s->fill_color;
        s->fill_low_color = s->fill_color;
        s->label_color = GBAR89_RGBA(220, 255, 220, 255);
        return;
    }
    if (theme_id == GBAR89_THEME_BOSS) {
        s->fill_color = GBAR89_RGBA(220, 67, 79, 255);
        s->fill_high_color = s->fill_color;
        s->fill_mid_color = GBAR89_RGBA(247, 174, 69, 255);
        s->fill_low_color = GBAR89_RGBA(178, 38, 55, 255);
        s->lag_color = GBAR89_RGBA(247, 174, 69, 255);
        s->border_color = GBAR89_RGBA(230, 160, 160, 255);
        s->pattern_color = GBAR89_RGBA(255, 230, 230, 55);
        return;
    }
    if (theme_id == GBAR89_THEME_MONO) {
        s->background_color = GBAR89_RGBA(12, 12, 12, 255);
        s->track_color = GBAR89_RGBA(35, 35, 35, 255);
        s->border_color = GBAR89_RGBA(160, 160, 160, 255);
        s->fill_color = GBAR89_RGBA(220, 220, 220, 255);
        s->fill_high_color = s->fill_color;
        s->fill_mid_color = s->fill_color;
        s->fill_low_color = s->fill_color;
        s->label_color = GBAR89_RGBA(245, 245, 245, 255);
        s->pattern_color = GBAR89_RGBA(255, 255, 255, 45);
        return;
    }
    if (theme_id == GBAR89_THEME_TOXIC) {
        s->fill_color = GBAR89_RGBA(158, 93, 214, 255);
        s->fill_high_color = s->fill_color;
        s->fill_mid_color = GBAR89_RGBA(120, 210, 90, 255);
        s->fill_low_color = GBAR89_RGBA(90, 180, 70, 255);
        s->poison_color = s->fill_color;
        s->pattern_color = GBAR89_RGBA(210, 255, 180, 65);
        return;
    }
}

void gbar89_apply_theme(GBar89_Meter *m, int theme_id)
{
    if (m == 0) {
        return;
    }
    gbar89_apply_style_theme(&m->style, theme_id);
}

void gbar89_init(GBar89_Meter *m)
{
    int i;

    if (m == 0) {
        return;
    }

    m->x = 0;
    m->y = 0;
    m->w = 100;
    m->h = 12;

    m->min_value = 0;
    m->max_value = 100;
    m->value = 100;
    m->visual_value = 100;
    m->lag_value = 100;
    m->start_value = 0;
    m->start_visual_value = 0;
    m->symmetry_origin = 0;

    m->overlay_min_value = 0;
    m->overlay_max_value = 100;
    m->overlay_value = 0;
    m->overlay_visual_value = 0;

    m->direction = GBAR89_DIR_LEFT_TO_RIGHT;
    m->overlay_direction = GBAR89_DIR_LEFT_TO_RIGHT;
    m->state = GBAR89_STATE_NORMAL;
    m->mode = GBAR89_MODE_NORMAL;
    m->flags = GBAR89_FLAG_DEFAULTS;

    m->pattern_id = GBAR89_PATTERN_NONE;
    m->pattern_step = 8;
    m->pattern_size = 1;

    m->marker_count = 0;
    for (i = 0; i < GBAR89_MAX_MARKERS; ++i) {
        m->markers[i] = 0;
    }

    m->layer_count = 1;
    m->layer_size = 100;
    m->segment_count = 1;

    m->visual_speed_per_second = 0;
    m->lag_speed_per_second = 0;
    m->overlay_speed_per_second = 0;
    m->start_speed_per_second = 0;

    m->indeterminate_phase = 0;
    m->indeterminate_speed_per_second = 350;
    m->indeterminate_block_percent = 300;

    m->label_mode = GBAR89_LABEL_NONE;
    m->label_anchor = GBAR89_LABEL_ANCHOR_CENTER;
    m->label_text[0] = '\0';
    m->unit_text[0] = '\0';

    gbar89_init_style(&m->style);
}

void gbar89_set_rect(GBar89_Meter *m, int x, int y, int w, int h)
{
    if (m == 0) {
        return;
    }
    m->x = x;
    m->y = y;
    m->w = w;
    m->h = h;
}

void gbar89_set_range(GBar89_Meter *m, long min_value, long max_value)
{
    long old_value;
    long old_visual;
    long old_lag;
    long old_start;
    long old_start_visual;
    long old_origin;

    if (m == 0) {
        return;
    }
    old_value = m->value;
    old_visual = m->visual_value;
    old_lag = m->lag_value;
    old_start = m->start_value;
    old_start_visual = m->start_visual_value;
    old_origin = m->symmetry_origin;
    m->min_value = min_value;
    m->max_value = max_value;
    if (m->min_value == m->max_value) {
        m->max_value = m->min_value + 1L;
    }
    if (m->min_value > m->max_value) {
        long tmp;
        tmp = m->min_value;
        m->min_value = m->max_value;
        m->max_value = tmp;
    }
    m->value = gbar89_clamp_value(m, old_value);
    m->visual_value = gbar89_clamp_value(m, old_visual);
    m->lag_value = gbar89_clamp_value(m, old_lag);
    m->start_value = gbar89_clamp_value(m, old_start);
    m->start_visual_value = gbar89_clamp_value(m, old_start_visual);
    m->symmetry_origin = gbar89_clamp_value(m, old_origin);
}

void gbar89_set_value(GBar89_Meter *m, long value)
{
    if (m == 0) {
        return;
    }
    m->value = gbar89_clamp_value(m, value);
}

void gbar89_set_visual_value(GBar89_Meter *m, long value)
{
    if (m == 0) {
        return;
    }
    m->visual_value = gbar89_clamp_value(m, value);
}

void gbar89_set_lag_value(GBar89_Meter *m, long value)
{
    if (m == 0) {
        return;
    }
    m->lag_value = gbar89_clamp_value(m, value);
}

void gbar89_set_start_value(GBar89_Meter *m, long value)
{
    if (m == 0) {
        return;
    }
    m->start_value = gbar89_clamp_value(m, value);
}

void gbar89_set_start_visual_value(GBar89_Meter *m, long value)
{
    if (m == 0) {
        return;
    }
    m->start_visual_value = gbar89_clamp_value(m, value);
}

void gbar89_set_symmetry_origin(GBar89_Meter *m, long value)
{
    if (m == 0) {
        return;
    }
    m->symmetry_origin = gbar89_clamp_value(m, value);
}

void gbar89_set_mode(GBar89_Meter *m, int mode)
{
    if (m == 0) {
        return;
    }
    if (gbar89_is_mode_valid(mode) == 0) {
        return;
    }
    m->mode = mode;
}

void gbar89_set_direction(GBar89_Meter *m, int direction)
{
    if (m == 0) {
        return;
    }
    if (gbar89_is_direction_valid(direction) == 0) {
        return;
    }
    m->direction = direction;
}

void gbar89_set_state(GBar89_Meter *m, int state)
{
    if (m == 0) {
        return;
    }
    if (gbar89_is_state_valid(state) == 0) {
        return;
    }
    m->state = state;
}

void gbar89_set_pattern(GBar89_Meter *m, int pattern_id,
                        int pattern_step, int pattern_size)
{
    if (m == 0) {
        return;
    }
    if (pattern_id < GBAR89_PATTERN_NONE) {
        pattern_id = GBAR89_PATTERN_NONE;
    }
    if (pattern_id > GBAR89_PATTERN_HORIZONTAL_STRIPES) {
        pattern_id = GBAR89_PATTERN_NONE;
    }
    if (pattern_step <= 0) {
        pattern_step = 1;
    }
    if (pattern_size <= 0) {
        pattern_size = 1;
    }
    m->pattern_id = pattern_id;
    m->pattern_step = pattern_step;
    m->pattern_size = pattern_size;
}

void gbar89_set_segments(GBar89_Meter *m, int segment_count, int gap)
{
    if (m == 0) {
        return;
    }
    if (segment_count < 1) {
        segment_count = 1;
    }
    if (gap < 0) {
        gap = 0;
    }
    m->segment_count = segment_count;
    m->style.segment_gap = gap;
    if (segment_count > 1) {
        m->flags |= GBAR89_FLAG_SEGMENTED;
    } else {
        m->flags &= ~GBAR89_FLAG_SEGMENTED;
    }
}

void gbar89_set_layers(GBar89_Meter *m, int layer_count, long layer_size)
{
    if (m == 0) {
        return;
    }
    if (layer_count < 1) {
        layer_count = 1;
    }
    if (layer_size <= 0) {
        layer_size = 1;
    }
    m->layer_count = layer_count;
    m->layer_size = layer_size;
    if (layer_count > 1) {
        m->flags |= GBAR89_FLAG_LAYERED;
    } else {
        m->flags &= ~GBAR89_FLAG_LAYERED;
    }
}

void gbar89_set_speeds(GBar89_Meter *m, long visual_speed_per_second,
                       long lag_speed_per_second,
                       long overlay_speed_per_second)
{
    if (m == 0) {
        return;
    }
    if (visual_speed_per_second < 0L) {
        visual_speed_per_second = 0L;
    }
    if (lag_speed_per_second < 0L) {
        lag_speed_per_second = 0L;
    }
    if (overlay_speed_per_second < 0L) {
        overlay_speed_per_second = 0L;
    }
    m->visual_speed_per_second = visual_speed_per_second;
    m->lag_speed_per_second = lag_speed_per_second;
    m->overlay_speed_per_second = overlay_speed_per_second;
}

void gbar89_set_start_speed(GBar89_Meter *m, long start_speed_per_second)
{
    if (m == 0) {
        return;
    }
    if (start_speed_per_second < 0L) {
        start_speed_per_second = 0L;
    }
    m->start_speed_per_second = start_speed_per_second;
}

void gbar89_set_indeterminate(GBar89_Meter *m, long phase1000,
                              long speed1000_per_second,
                              int block_percent1000)
{
    if (m == 0) {
        return;
    }
    phase1000 %= 1000L;
    if (phase1000 < 0L) {
        phase1000 += 1000L;
    }
    if (speed1000_per_second < 0L) {
        speed1000_per_second = 0L;
    }
    if (block_percent1000 < 50) {
        block_percent1000 = 50;
    }
    if (block_percent1000 > 1000) {
        block_percent1000 = 1000;
    }
    m->indeterminate_phase = phase1000;
    m->indeterminate_speed_per_second = speed1000_per_second;
    m->indeterminate_block_percent = block_percent1000;
}

void gbar89_set_label_mode(GBar89_Meter *m, int label_mode)
{
    if (m == 0) {
        return;
    }
    if (gbar89_is_label_mode_valid(label_mode) == 0) {
        return;
    }
    m->label_mode = label_mode;
    if (label_mode == GBAR89_LABEL_NONE) {
        m->flags &= ~GBAR89_FLAG_DRAW_LABEL;
    } else {
        m->flags |= GBAR89_FLAG_DRAW_LABEL;
    }
}

void gbar89_set_label_anchor(GBar89_Meter *m, int label_anchor)
{
    if (m == 0) {
        return;
    }
    if (gbar89_is_label_anchor_valid(label_anchor) == 0) {
        return;
    }
    m->label_anchor = label_anchor;
}

void gbar89_set_label_text(GBar89_Meter *m, const char *text)
{
    if (m == 0) {
        return;
    }
    gbar89_copy_string(m->label_text, GBAR89_LABEL_TEXT_MAX, text);
}

void gbar89_set_unit_text(GBar89_Meter *m, const char *text)
{
    if (m == 0) {
        return;
    }
    gbar89_copy_string(m->unit_text, GBAR89_UNIT_TEXT_MAX, text);
}

void gbar89_clear_markers(GBar89_Meter *m)
{
    if (m == 0) {
        return;
    }
    m->marker_count = 0;
}

int gbar89_add_marker(GBar89_Meter *m, long value)
{
    if (m == 0) {
        return 0;
    }
    if (m->marker_count >= GBAR89_MAX_MARKERS) {
        return 0;
    }
    m->markers[m->marker_count] = value;
    m->marker_count += 1;
    return 1;
}

void gbar89_set_overlay_range(GBar89_Meter *m,
                              long min_value, long max_value)
{
    if (m == 0) {
        return;
    }
    m->overlay_min_value = min_value;
    m->overlay_max_value = max_value;
    if (m->overlay_min_value == m->overlay_max_value) {
        m->overlay_max_value = m->overlay_min_value + 1L;
    }
    if (m->overlay_min_value > m->overlay_max_value) {
        long tmp;
        tmp = m->overlay_min_value;
        m->overlay_min_value = m->overlay_max_value;
        m->overlay_max_value = tmp;
    }
    m->overlay_value = gbar89_clamp_long(m->overlay_value,
                                         m->overlay_min_value,
                                         m->overlay_max_value);
    m->overlay_visual_value = gbar89_clamp_long(m->overlay_visual_value,
                                                m->overlay_min_value,
                                                m->overlay_max_value);
}

void gbar89_set_overlay_value(GBar89_Meter *m, long value)
{
    if (m == 0) {
        return;
    }
    m->overlay_value = gbar89_clamp_long(value,
                                         m->overlay_min_value,
                                         m->overlay_max_value);
}

void gbar89_set_overlay_visual_value(GBar89_Meter *m, long value)
{
    if (m == 0) {
        return;
    }
    m->overlay_visual_value = gbar89_clamp_long(value,
                                                m->overlay_min_value,
                                                m->overlay_max_value);
}

void gbar89_set_overlay_direction(GBar89_Meter *m, int direction)
{
    if (m == 0) {
        return;
    }
    if (gbar89_is_direction_valid(direction) == 0) {
        return;
    }
    m->overlay_direction = direction;
}

long gbar89_validate_meter(const GBar89_Meter *m)
{
    long result;

    if (m == 0) {
        return GBAR89_VALIDATE_NULL;
    }

    result = GBAR89_VALIDATE_OK;
    if (m->w <= 0 || m->h <= 0) {
        result |= GBAR89_VALIDATE_RECT;
    }
    if (m->min_value >= m->max_value) {
        result |= GBAR89_VALIDATE_RANGE;
    }
    if (m->style.padding_left < 0 || m->style.padding_top < 0 ||
        m->style.padding_right < 0 || m->style.padding_bottom < 0 ||
        m->style.border_size < 0 || m->style.marker_size < 0 ||
        m->style.label_padding < 0 || m->style.label_shadow_offset < 0) {
        result |= GBAR89_VALIDATE_PADDING;
    }
    if (m->marker_count < 0 || m->marker_count > GBAR89_MAX_MARKERS) {
        result |= GBAR89_VALIDATE_MARKERS;
    }
    if (m->layer_count < 1 || m->layer_size <= 0) {
        result |= GBAR89_VALIDATE_LAYERS;
    }
    if (m->segment_count < 1 || m->style.segment_gap < 0) {
        result |= GBAR89_VALIDATE_SEGMENTS;
    }
    if (m->pattern_id < GBAR89_PATTERN_NONE ||
        m->pattern_id > GBAR89_PATTERN_HORIZONTAL_STRIPES ||
        m->pattern_step <= 0 || m->pattern_size <= 0) {
        result |= GBAR89_VALIDATE_PATTERN;
    }
    if (m->overlay_min_value >= m->overlay_max_value) {
        result |= GBAR89_VALIDATE_OVERLAY_RANGE;
    }
    if (gbar89_is_direction_valid(m->direction) == 0 ||
        gbar89_is_direction_valid(m->overlay_direction) == 0) {
        result |= GBAR89_VALIDATE_DIRECTION;
    }
    if (gbar89_is_state_valid(m->state) == 0) {
        result |= GBAR89_VALIDATE_STATE;
    }
    if (gbar89_is_mode_valid(m->mode) == 0) {
        result |= GBAR89_VALIDATE_MODE;
    }
    if (gbar89_is_label_mode_valid(m->label_mode) == 0 ||
        gbar89_is_label_anchor_valid(m->label_anchor) == 0) {
        result |= GBAR89_VALIDATE_LABEL;
    }
    return result;
}

long gbar89_sanitize_meter(GBar89_Meter *m)
{
    long result;

    result = gbar89_validate_meter(m);
    if (m == 0) {
        return result;
    }

    if (m->w < 0) {
        m->x += m->w;
        m->w = -m->w;
    }
    if (m->h < 0) {
        m->y += m->h;
        m->h = -m->h;
    }
    if (m->w == 0) {
        m->w = 1;
    }
    if (m->h == 0) {
        m->h = 1;
    }
    if (m->min_value == m->max_value) {
        m->max_value = m->min_value + 1L;
    }
    if (m->min_value > m->max_value) {
        long tmp;
        tmp = m->min_value;
        m->min_value = m->max_value;
        m->max_value = tmp;
    }
    if (m->style.border_size < 0) {
        m->style.border_size = 0;
    }
    if (m->style.marker_size < 0) {
        m->style.marker_size = 0;
    }
    if (m->style.pip_size < 1) {
        m->style.pip_size = 1;
    }
    if (m->style.cap_size < 0) {
        m->style.cap_size = 0;
    }
    if (m->style.segment_gap < 0) {
        m->style.segment_gap = 0;
    }
    if (m->style.padding_left < 0) {
        m->style.padding_left = 0;
    }
    if (m->style.padding_top < 0) {
        m->style.padding_top = 0;
    }
    if (m->style.padding_right < 0) {
        m->style.padding_right = 0;
    }
    if (m->style.padding_bottom < 0) {
        m->style.padding_bottom = 0;
    }
    if (m->style.label_padding < 0) {
        m->style.label_padding = 0;
    }
    if (m->style.label_shadow_offset < 0) {
        m->style.label_shadow_offset = 0;
    }
    if (m->marker_count < 0) {
        m->marker_count = 0;
    }
    if (m->marker_count > GBAR89_MAX_MARKERS) {
        m->marker_count = GBAR89_MAX_MARKERS;
    }
    if (m->layer_count < 1) {
        m->layer_count = 1;
    }
    if (m->layer_size <= 0L) {
        m->layer_size = 1L;
    }
    if (m->segment_count < 1) {
        m->segment_count = 1;
    }
    if (m->pattern_id < GBAR89_PATTERN_NONE ||
        m->pattern_id > GBAR89_PATTERN_HORIZONTAL_STRIPES) {
        m->pattern_id = GBAR89_PATTERN_NONE;
    }
    if (m->pattern_step <= 0) {
        m->pattern_step = 1;
    }
    if (m->pattern_size <= 0) {
        m->pattern_size = 1;
    }
    if (m->overlay_min_value == m->overlay_max_value) {
        m->overlay_max_value = m->overlay_min_value + 1L;
    }
    if (m->overlay_min_value > m->overlay_max_value) {
        long otmp;
        otmp = m->overlay_min_value;
        m->overlay_min_value = m->overlay_max_value;
        m->overlay_max_value = otmp;
    }
    if (gbar89_is_direction_valid(m->direction) == 0) {
        m->direction = GBAR89_DIR_LEFT_TO_RIGHT;
    }
    if (gbar89_is_direction_valid(m->overlay_direction) == 0) {
        m->overlay_direction = m->direction;
    }
    if (gbar89_is_state_valid(m->state) == 0) {
        m->state = GBAR89_STATE_NORMAL;
    }
    if (gbar89_is_mode_valid(m->mode) == 0) {
        m->mode = GBAR89_MODE_NORMAL;
    }
    if (gbar89_is_label_mode_valid(m->label_mode) == 0) {
        m->label_mode = GBAR89_LABEL_NONE;
    }
    if (gbar89_is_label_anchor_valid(m->label_anchor) == 0) {
        m->label_anchor = GBAR89_LABEL_ANCHOR_CENTER;
    }
    if (m->visual_speed_per_second < 0L) {
        m->visual_speed_per_second = 0L;
    }
    if (m->lag_speed_per_second < 0L) {
        m->lag_speed_per_second = 0L;
    }
    if (m->overlay_speed_per_second < 0L) {
        m->overlay_speed_per_second = 0L;
    }
    if (m->start_speed_per_second < 0L) {
        m->start_speed_per_second = 0L;
    }
    m->indeterminate_phase %= 1000L;
    if (m->indeterminate_phase < 0L) {
        m->indeterminate_phase += 1000L;
    }
    if (m->indeterminate_speed_per_second < 0L) {
        m->indeterminate_speed_per_second = 0L;
    }
    if (m->indeterminate_block_percent < 50) {
        m->indeterminate_block_percent = 50;
    }
    if (m->indeterminate_block_percent > 1000) {
        m->indeterminate_block_percent = 1000;
    }

    m->value = gbar89_clamp_value(m, m->value);
    m->visual_value = gbar89_clamp_value(m, m->visual_value);
    m->lag_value = gbar89_clamp_value(m, m->lag_value);
    m->start_value = gbar89_clamp_value(m, m->start_value);
    m->start_visual_value = gbar89_clamp_value(m, m->start_visual_value);
    m->symmetry_origin = gbar89_clamp_value(m, m->symmetry_origin);
    m->overlay_value = gbar89_clamp_long(m->overlay_value,
                                         m->overlay_min_value,
                                         m->overlay_max_value);
    m->overlay_visual_value = gbar89_clamp_long(m->overlay_visual_value,
                                                m->overlay_min_value,
                                                m->overlay_max_value);
    return result;
}

static long gbar89_approach_long(long current, long target,
                                 long speed_per_second, long dt_ms)
{
    long step;
    long diff;

    if (dt_ms <= 0L) {
        return current;
    }
    if (speed_per_second <= 0L) {
        return target;
    }
    if (dt_ms > 1000000L) {
        dt_ms = 1000000L;
    }
    if (speed_per_second > 1000000L) {
        speed_per_second = 1000000L;
    }
    step = (speed_per_second * dt_ms + 999L) / 1000L;
    if (step < 1L) {
        step = 1L;
    }
    if (current < target) {
        diff = target - current;
        if (diff <= step) {
            return target;
        }
        return current + step;
    }
    if (current > target) {
        diff = current - target;
        if (diff <= step) {
            return target;
        }
        return current - step;
    }
    return current;
}

void gbar89_tick(GBar89_Meter *m, long dt_ms)
{
    if (m == 0) {
        return;
    }
    gbar89_sanitize_meter(m);

    m->visual_value = gbar89_approach_long(m->visual_value,
                                           m->value,
                                           m->visual_speed_per_second,
                                           dt_ms);
    m->lag_value = gbar89_approach_long(m->lag_value,
                                        m->value,
                                        m->lag_speed_per_second,
                                        dt_ms);
    m->overlay_visual_value = gbar89_approach_long(m->overlay_visual_value,
                                                   m->overlay_value,
                                                   m->overlay_speed_per_second,
                                                   dt_ms);
    m->start_visual_value = gbar89_approach_long(m->start_visual_value,
                                                 m->start_value,
                                                 m->start_speed_per_second,
                                                 dt_ms);
    if ((m->flags & GBAR89_FLAG_INDETERMINATE) != 0 && dt_ms > 0L) {
        long delta;
        long dt_phase;

        dt_phase = dt_ms;
        if (dt_phase > 10000L) {
            dt_phase = 10000L;
        }
        delta = gbar89_mul_div_round_clamped(m->indeterminate_speed_per_second,
                                             dt_phase, 1000L, LONG_MAX);
        delta %= 1000L;
        m->indeterminate_phase += delta;
        m->indeterminate_phase %= 1000L;
        if (m->indeterminate_phase < 0L) {
            m->indeterminate_phase += 1000L;
        }
    }
    if ((m->flags & GBAR89_FLAG_AUTO_STATE) != 0) {
        m->state = gbar89_auto_state_for_value(m->value,
                                               m->min_value,
                                               m->max_value);
    }
}

static GBar89_Rect gbar89_inner_rect(const GBar89_Meter *m)
{
    GBar89_Rect r;
    int b;

    b = m->style.border_size;
    r.x = m->x + b + m->style.padding_left;
    r.y = m->y + b + m->style.padding_top;
    r.w = m->w - b * 2 - m->style.padding_left - m->style.padding_right;
    r.h = m->h - b * 2 - m->style.padding_top - m->style.padding_bottom;
    if (r.w < 0) {
        r.w = 0;
    }
    if (r.h < 0) {
        r.h = 0;
    }
    return r;
}

static void gbar89_draw_border(const GBar89_Meter *m,
                               const GBar89_RenderOps *ops)
{
    int b;
    int i;

    b = m->style.border_size;
    if (b <= 0) {
        return;
    }
    for (i = 0; i < b; ++i) {
        gbar89_ops_rect(ops, m->x + i, m->y + i,
                        m->w - i * 2, 1, m->style.border_color);
        gbar89_ops_rect(ops, m->x + i, m->y + m->h - 1 - i,
                        m->w - i * 2, 1, m->style.border_color);
        gbar89_ops_rect(ops, m->x + i, m->y + i,
                        1, m->h - i * 2, m->style.border_color);
        gbar89_ops_rect(ops, m->x + m->w - 1 - i, m->y + i,
                        1, m->h - i * 2, m->style.border_color);
    }
}

static long gbar89_effective_draw_value(const GBar89_Meter *m,
                                        long value)
{
    long v;
    long layer_min;
    long layer_value;

    v = gbar89_clamp_value(m, value);
    if ((m->flags & GBAR89_FLAG_LAYERED) == 0) {
        return v;
    }
    if (m->layer_count <= 1 || m->layer_size <= 0L) {
        return v;
    }
    if (v <= m->min_value) {
        return m->min_value;
    }

    layer_value = (v - m->min_value) % m->layer_size;
    if (layer_value == 0L && v > m->min_value) {
        layer_value = m->layer_size;
    }
    layer_min = m->min_value;
    return layer_min + layer_value;
}

static unsigned long gbar89_fill_color_for_state(const GBar89_Meter *m)
{
    int state;

    state = m->state;
    if ((m->flags & GBAR89_FLAG_AUTO_STATE) != 0) {
        state = gbar89_auto_state_for_value(m->value,
                                            m->min_value,
                                            m->max_value);
    }
    if (state == GBAR89_STATE_FINE) {
        return m->style.fill_high_color;
    }
    if (state == GBAR89_STATE_CAUTION) {
        return m->style.fill_mid_color;
    }
    if (state == GBAR89_STATE_DANGER) {
        return m->style.fill_low_color;
    }
    if (state == GBAR89_STATE_POISONED) {
        return m->style.poison_color;
    }
    if (state == GBAR89_STATE_FROZEN) {
        return m->style.frozen_color;
    }
    if (state == GBAR89_STATE_BURNING) {
        return m->style.burning_color;
    }
    if (state == GBAR89_STATE_SHIELDED) {
        return m->style.shielded_color;
    }
    if (state == GBAR89_STATE_CUSTOM) {
        return m->style.custom_color;
    }
    return m->style.fill_color;
}

static GBar89_Rect gbar89_value_rect(GBar89_Rect area, int direction,
                                     long value,
                                     long min_value,
                                     long max_value)
{
    GBar89_Rect r;
    long p;
    int amount;

    r = area;
    p = gbar89_percent1000(value, min_value, max_value);

    if (direction == GBAR89_DIR_TOP_TO_BOTTOM ||
        direction == GBAR89_DIR_BOTTOM_TO_TOP) {
        amount = (int)(((long)area.h * p + 500L) / 1000L);
        if (direction == GBAR89_DIR_TOP_TO_BOTTOM) {
            r.y = area.y;
            r.h = amount;
        } else {
            r.y = area.y + area.h - amount;
            r.h = amount;
        }
    } else if (direction == GBAR89_DIR_RIGHT_TO_LEFT) {
        amount = (int)(((long)area.w * p + 500L) / 1000L);
        r.x = area.x + area.w - amount;
        r.w = amount;
    } else if (direction == GBAR89_DIR_CENTER_OUT) {
        amount = (int)(((long)area.w * p + 500L) / 1000L);
        r.x = area.x + area.w / 2 - amount / 2;
        r.w = amount;
    } else {
        amount = (int)(((long)area.w * p + 500L) / 1000L);
        r.x = area.x;
        r.w = amount;
    }

    if (r.w < 0) {
        r.w = 0;
    }
    if (r.h < 0) {
        r.h = 0;
    }
    return r;
}

static int gbar89_axis_pos_from_percent(int length, long percent1000,
                                         int reverse)
{
    long pos;

    if (length <= 0) {
        return 0;
    }
    percent1000 = gbar89_clamp_long(percent1000, 0L, 1000L);
    pos = gbar89_mul_div_round_clamped((long)length, percent1000,
                                       1000L, (long)length);
    if (reverse != 0) {
        pos = (long)length - pos;
    }
    if (pos < 0L) {
        pos = 0L;
    }
    if (pos > (long)length) {
        pos = (long)length;
    }
    return (int)pos;
}

static GBar89_Rect gbar89_range_value_rect(GBar89_Rect area, int direction,
                                           long start_value, long end_value,
                                           long min_value, long max_value)
{
    GBar89_Rect r;
    long p0;
    long p1;
    int a;
    int b;
    int reverse;

    r = area;
    if (direction == GBAR89_DIR_CENTER_OUT ||
        direction == GBAR89_DIR_OUTSIDE_IN) {
        return gbar89_value_rect(area, direction, end_value,
                                 min_value, max_value);
    }

    p0 = gbar89_percent1000(start_value, min_value, max_value);
    p1 = gbar89_percent1000(end_value, min_value, max_value);

    if (direction == GBAR89_DIR_TOP_TO_BOTTOM ||
        direction == GBAR89_DIR_BOTTOM_TO_TOP) {
        reverse = direction == GBAR89_DIR_BOTTOM_TO_TOP;
        a = gbar89_axis_pos_from_percent(area.h, p0, reverse);
        b = gbar89_axis_pos_from_percent(area.h, p1, reverse);
        if (a > b) {
            int t;
            t = a;
            a = b;
            b = t;
        }
        r.x = area.x;
        r.y = area.y + a;
        r.w = area.w;
        r.h = b - a;
    } else {
        reverse = direction == GBAR89_DIR_RIGHT_TO_LEFT;
        a = gbar89_axis_pos_from_percent(area.w, p0, reverse);
        b = gbar89_axis_pos_from_percent(area.w, p1, reverse);
        if (a > b) {
            int t;
            t = a;
            a = b;
            b = t;
        }
        r.x = area.x + a;
        r.y = area.y;
        r.w = b - a;
        r.h = area.h;
    }
    if (r.w < 0) {
        r.w = 0;
    }
    if (r.h < 0) {
        r.h = 0;
    }
    return r;
}

static void gbar89_draw_pattern_rect(const GBar89_Meter *m,
                                     const GBar89_RenderOps *ops,
                                     GBar89_Rect r)
{
    int step;
    int size;
    int x;
    int y;
    int start;

    if ((m->flags & GBAR89_FLAG_DRAW_PATTERN) == 0) {
        return;
    }
    if (m->pattern_id == GBAR89_PATTERN_NONE) {
        return;
    }
    if (gbar89_rect_is_empty(r) != 0) {
        return;
    }

    step = m->pattern_step;
    size = m->pattern_size;
    if (step <= 0) {
        step = 1;
    }
    if (size <= 0) {
        size = 1;
    }

    if (m->pattern_id == GBAR89_PATTERN_TICKS ||
        m->pattern_id == GBAR89_PATTERN_VERTICAL_STRIPES) {
        for (x = r.x; x < r.x + r.w; x += step) {
            gbar89_ops_rect(ops, x, r.y, size, r.h, m->style.pattern_color);
        }
        return;
    }

    if (m->pattern_id == GBAR89_PATTERN_HORIZONTAL_STRIPES) {
        for (y = r.y; y < r.y + r.h; y += step) {
            gbar89_ops_rect(ops, r.x, y, r.w, size, m->style.pattern_color);
        }
        return;
    }

    if (m->pattern_id == GBAR89_PATTERN_DOTS) {
        for (y = r.y; y < r.y + r.h; y += step) {
            for (x = r.x; x < r.x + r.w; x += step) {
                gbar89_ops_rect(ops, x, y, size, size,
                                m->style.pattern_color);
            }
        }
        return;
    }

    if (m->pattern_id == GBAR89_PATTERN_DIAGONAL ||
        m->pattern_id == GBAR89_PATTERN_CROSSHATCH) {
        gbar89_ops_push_clip(ops, r);
        for (start = r.x - r.h; start < r.x + r.w; start += step) {
            gbar89_ops_line(ops, start, r.y + r.h - 1,
                            start + r.h - 1, r.y,
                            m->style.pattern_color);
        }
        if (m->pattern_id == GBAR89_PATTERN_CROSSHATCH) {
            for (start = r.x; start < r.x + r.w + r.h; start += step) {
                gbar89_ops_line(ops, start, r.y,
                                start - r.h + 1, r.y + r.h - 1,
                                m->style.pattern_color);
            }
        }
        gbar89_ops_pop_clip(ops);
        return;
    }
}

static void gbar89_draw_single_fill_rect(const GBar89_Meter *m,
                                         const GBar89_RenderOps *ops,
                                         GBar89_Rect r,
                                         unsigned long color)
{
    if (gbar89_rect_is_empty(r) != 0) {
        return;
    }
    gbar89_ops_rect(ops, r.x, r.y, r.w, r.h, color);
    gbar89_draw_pattern_rect(m, ops, r);
}

static void gbar89_draw_regular_fill(const GBar89_Meter *m,
                                     const GBar89_RenderOps *ops,
                                     GBar89_Rect area,
                                     long value,
                                     long min_value,
                                     long max_value,
                                     int direction,
                                     unsigned long color)
{
    GBar89_Rect r;
    long p;
    int amount;
    int half;

    if (gbar89_rect_is_empty(area) != 0) {
        return;
    }

    if (direction == GBAR89_DIR_OUTSIDE_IN) {
        p = gbar89_percent1000(value, min_value, max_value);
        amount = (int)(((long)area.w * p + 500L) / 1000L);
        half = amount / 2;
        r.x = area.x;
        r.y = area.y;
        r.w = half;
        r.h = area.h;
        gbar89_draw_single_fill_rect(m, ops, r, color);
        r.x = area.x + area.w - (amount - half);
        r.y = area.y;
        r.w = amount - half;
        r.h = area.h;
        gbar89_draw_single_fill_rect(m, ops, r, color);
        return;
    }

    r = gbar89_value_rect(area, direction, value, min_value, max_value);
    gbar89_draw_single_fill_rect(m, ops, r, color);
}

static void gbar89_draw_segmented_fill(const GBar89_Meter *m,
                                       const GBar89_RenderOps *ops,
                                       GBar89_Rect area,
                                       long value,
                                       unsigned long color)
{
    int count;
    int gap;
    int i;
    int seg_main;
    int pos;
    long den;
    long total_num;
    long seg_start;
    long seg_end;
    long seg_den;
    long seg_num;
    GBar89_Rect seg;
    GBar89_Rect fill;

    count = m->segment_count;
    gap = m->style.segment_gap;
    if (count <= 1) {
        gbar89_draw_regular_fill(m, ops, area, value,
                                 m->min_value, m->max_value,
                                 m->direction, color);
        return;
    }
    if (m->direction == GBAR89_DIR_CENTER_OUT ||
        m->direction == GBAR89_DIR_OUTSIDE_IN) {
        gbar89_draw_regular_fill(m, ops, area, value,
                                 m->min_value, m->max_value,
                                 m->direction, color);
        return;
    }

    den = m->max_value - m->min_value;
    if (den <= 0L) {
        return;
    }
    total_num = gbar89_clamp_value(m, value) - m->min_value;

    if (m->direction == GBAR89_DIR_TOP_TO_BOTTOM ||
        m->direction == GBAR89_DIR_BOTTOM_TO_TOP) {
        seg_main = (area.h - gap * (count - 1)) / count;
        if (seg_main < 1) {
            seg_main = 1;
        }
        for (i = 0; i < count; ++i) {
            pos = area.y + i * (seg_main + gap);
            if (m->direction == GBAR89_DIR_BOTTOM_TO_TOP) {
                pos = area.y + area.h - (i + 1) * seg_main - i * gap;
            }
            seg.x = area.x;
            seg.y = pos;
            seg.w = area.w;
            seg.h = seg_main;
            seg_start = (den * (long)i) / (long)count;
            seg_end = (den * (long)(i + 1)) / (long)count;
            seg_den = seg_end - seg_start;
            seg_num = total_num - seg_start;
            seg_num = gbar89_clamp_long(seg_num, 0L, seg_den);
            fill = gbar89_value_rect(seg, m->direction,
                                     m->min_value + seg_num,
                                     m->min_value,
                                     m->min_value + seg_den);
            gbar89_draw_single_fill_rect(m, ops, fill, color);
        }
    } else {
        seg_main = (area.w - gap * (count - 1)) / count;
        if (seg_main < 1) {
            seg_main = 1;
        }
        for (i = 0; i < count; ++i) {
            pos = area.x + i * (seg_main + gap);
            if (m->direction == GBAR89_DIR_RIGHT_TO_LEFT) {
                pos = area.x + area.w - (i + 1) * seg_main - i * gap;
            }
            seg.x = pos;
            seg.y = area.y;
            seg.w = seg_main;
            seg.h = area.h;
            seg_start = (den * (long)i) / (long)count;
            seg_end = (den * (long)(i + 1)) / (long)count;
            seg_den = seg_end - seg_start;
            seg_num = total_num - seg_start;
            seg_num = gbar89_clamp_long(seg_num, 0L, seg_den);
            fill = gbar89_value_rect(seg, m->direction,
                                     m->min_value + seg_num,
                                     m->min_value,
                                     m->min_value + seg_den);
            gbar89_draw_single_fill_rect(m, ops, fill, color);
        }
    }
}

static void gbar89_draw_value_fill(const GBar89_Meter *m,
                                   const GBar89_RenderOps *ops,
                                   GBar89_Rect area,
                                   long value,
                                   int direction,
                                   unsigned long color)
{
    long draw_min;
    long draw_max;
    long start_value;
    GBar89_Rect r;

    draw_min = m->min_value;
    draw_max = m->max_value;
    if ((m->flags & GBAR89_FLAG_LAYERED) != 0 && m->layer_size > 0L) {
        draw_max = draw_min + m->layer_size;
    }

    if ((m->flags & GBAR89_FLAG_LAYERED) == 0 &&
        direction == m->direction &&
        (m->mode == GBAR89_MODE_RANGE ||
         m->mode == GBAR89_MODE_SYMMETRICAL)) {
        if (m->mode == GBAR89_MODE_RANGE) {
            start_value = m->start_visual_value;
        } else {
            start_value = m->symmetry_origin;
        }
        r = gbar89_range_value_rect(area, direction, start_value, value,
                                    draw_min, draw_max);
        gbar89_draw_single_fill_rect(m, ops, r, color);
        return;
    }

    if ((m->flags & GBAR89_FLAG_SEGMENTED) != 0 &&
        direction == m->direction) {
        gbar89_draw_segmented_fill(m, ops, area, value, color);
    } else {
        gbar89_draw_regular_fill(m, ops, area, value,
                                 draw_min, draw_max,
                                 direction, color);
    }
}

static void gbar89_draw_overlay_fill(const GBar89_Meter *m,
                                     const GBar89_RenderOps *ops,
                                     GBar89_Rect area)
{
    GBar89_Meter tmp;

    tmp = *m;
    tmp.min_value = m->overlay_min_value;
    tmp.max_value = m->overlay_max_value;
    tmp.value = m->overlay_visual_value;
    tmp.visual_value = m->overlay_visual_value;
    tmp.direction = m->overlay_direction;
    tmp.flags &= ~GBAR89_FLAG_SEGMENTED;
    gbar89_draw_regular_fill(&tmp, ops, area,
                             m->overlay_visual_value,
                             m->overlay_min_value,
                             m->overlay_max_value,
                             m->overlay_direction,
                             m->style.overlay_color);
}

static void gbar89_draw_markers(const GBar89_Meter *m,
                                const GBar89_RenderOps *ops,
                                GBar89_Rect area)
{
    int i;
    int ms;
    long p;
    int pos;
    long value;

    if ((m->flags & GBAR89_FLAG_DRAW_MARKERS) == 0) {
        return;
    }
    ms = m->style.marker_size;
    if (ms <= 0) {
        ms = 1;
    }
    for (i = 0; i < m->marker_count; ++i) {
        value = m->markers[i];
        p = gbar89_percent1000(value, m->min_value, m->max_value);
        if (m->direction == GBAR89_DIR_TOP_TO_BOTTOM ||
            m->direction == GBAR89_DIR_BOTTOM_TO_TOP) {
            pos = (int)(((long)area.h * p + 500L) / 1000L);
            if (m->direction == GBAR89_DIR_BOTTOM_TO_TOP) {
                pos = area.h - pos;
            }
            gbar89_ops_rect(ops, area.x, area.y + pos - ms / 2,
                            area.w, ms, m->style.marker_color);
        } else {
            pos = (int)(((long)area.w * p + 500L) / 1000L);
            if (m->direction == GBAR89_DIR_RIGHT_TO_LEFT) {
                pos = area.w - pos;
            }
            if (m->direction == GBAR89_DIR_CENTER_OUT) {
                pos = area.w / 2 + pos / 2;
            }
            gbar89_ops_rect(ops, area.x + pos - ms / 2, area.y,
                            ms, area.h, m->style.marker_color);
        }
    }
}

static int gbar89_layers_above_visible(const GBar89_Meter *m)
{
    long v;
    long above;

    if (m->layer_size <= 0L) {
        return 0;
    }
    v = gbar89_clamp_value(m, m->value) - m->min_value;
    if (v <= 0L) {
        return 0;
    }
    above = (v - 1L) / m->layer_size;
    if (above < 0L) {
        above = 0L;
    }
    if (above > (long)(m->layer_count - 1)) {
        above = (long)(m->layer_count - 1);
    }
    return (int)above;
}

static void gbar89_draw_layer_pips(const GBar89_Meter *m,
                                   const GBar89_RenderOps *ops,
                                   GBar89_Rect area)
{
    int above;
    int i;
    int size;
    int gap;
    int x;
    int y;

    if ((m->flags & GBAR89_FLAG_DRAW_LAYER_PIPS) == 0) {
        return;
    }
    if ((m->flags & GBAR89_FLAG_LAYERED) == 0) {
        return;
    }
    above = gbar89_layers_above_visible(m);
    if (above <= 0) {
        return;
    }
    size = m->style.pip_size;
    if (size < 1) {
        size = 1;
    }
    gap = 2;
    x = area.x + area.w + 5;
    y = area.y + (area.h - size) / 2;
    for (i = 0; i < above; ++i) {
        gbar89_ops_rect(ops, x + i * (size + gap), y,
                        size, size, m->style.pip_color);
    }
}

static void gbar89_draw_caps(const GBar89_Meter *m,
                             const GBar89_RenderOps *ops,
                             GBar89_Rect area)
{
    int c;

    if ((m->flags & GBAR89_FLAG_DRAW_CAPS) == 0) {
        return;
    }
    c = m->style.cap_size;
    if (c <= 0) {
        return;
    }
    gbar89_ops_rect(ops, area.x - c, area.y, c, area.h,
                    m->style.cap_color);
    gbar89_ops_rect(ops, area.x + area.w, area.y, c, area.h,
                    m->style.cap_color);
}

static void gbar89_draw_indeterminate(const GBar89_Meter *m,
                                      const GBar89_RenderOps *ops,
                                      GBar89_Rect area,
                                      unsigned long color)
{
    GBar89_Rect block_rect;
    GBar89_Rect clipped;
    long phase;
    int block;
    int travel;
    int offset;
    int vertical;
    int reverse;

    if (gbar89_rect_is_empty(area) != 0) {
        return;
    }

    phase = gbar89_clamp_long(m->indeterminate_phase, 0L, 999L);
    vertical = (m->direction == GBAR89_DIR_TOP_TO_BOTTOM ||
                m->direction == GBAR89_DIR_BOTTOM_TO_TOP);
    reverse = (m->direction == GBAR89_DIR_RIGHT_TO_LEFT ||
               m->direction == GBAR89_DIR_BOTTOM_TO_TOP);

    if (vertical != 0) {
        block = (int)gbar89_mul_div_round_clamped((long)area.h,
                                                  (long)m->indeterminate_block_percent,
                                                  1000L, (long)area.h);
        if (block < 1) {
            block = 1;
        }
        travel = area.h + block;
        offset = (int)gbar89_mul_div_round_clamped((long)travel, phase,
                                                   1000L, (long)travel);
        if (reverse != 0) {
            offset = travel - offset;
        }
        block_rect.x = area.x;
        block_rect.y = area.y + offset - block;
        block_rect.w = area.w;
        block_rect.h = block;
    } else {
        block = (int)gbar89_mul_div_round_clamped((long)area.w,
                                                  (long)m->indeterminate_block_percent,
                                                  1000L, (long)area.w);
        if (block < 1) {
            block = 1;
        }
        travel = area.w + block;
        offset = (int)gbar89_mul_div_round_clamped((long)travel, phase,
                                                   1000L, (long)travel);
        if (reverse != 0) {
            offset = travel - offset;
        }
        block_rect.x = area.x + offset - block;
        block_rect.y = area.y;
        block_rect.w = block;
        block_rect.h = area.h;
    }

    clipped = gbar89_intersect_rect(area, block_rect);
    if (gbar89_rect_is_empty(clipped) != 0) {
        return;
    }
    if (m->style.pulse_color != 0UL) {
        color = m->style.pulse_color;
    }
    gbar89_draw_single_fill_rect(m, ops, clipped, color);
}

static void gbar89_build_label(const GBar89_Meter *m, char *out,
                                  int out_size)
{
    long pct;

    if (out == 0 || out_size <= 0) {
        return;
    }
    out[0] = '\0';
    if (m == 0) {
        return;
    }
    pct = gbar89_percent1000(m->visual_value, m->min_value, m->max_value);
    if (m->label_mode == GBAR89_LABEL_PERCENT) {
        sprintf(out, "%ld%%", (pct + 5L) / 10L);
    } else if (m->label_mode == GBAR89_LABEL_VALUE) {
        if (m->unit_text[0] != '\0') {
            sprintf(out, "%ld %s", m->visual_value, m->unit_text);
        } else {
            sprintf(out, "%ld", m->visual_value);
        }
    } else if (m->label_mode == GBAR89_LABEL_VALUE_MAX) {
        if (m->unit_text[0] != '\0') {
            sprintf(out, "%ld/%ld %s", m->visual_value,
                    m->max_value, m->unit_text);
        } else {
            sprintf(out, "%ld/%ld", m->visual_value, m->max_value);
        }
    } else if (m->label_mode == GBAR89_LABEL_TASK) {
        if (m->label_text[0] != '\0') {
            sprintf(out, "%s %ld%%", m->label_text, (pct + 5L) / 10L);
        } else {
            sprintf(out, "%ld%%", (pct + 5L) / 10L);
        }
    } else if (m->label_mode == GBAR89_LABEL_CUSTOM) {
        gbar89_copy_string(out, out_size, m->label_text);
    }
}

static void gbar89_draw_label(const GBar89_Meter *m,
                              const GBar89_RenderOps *ops,
                              GBar89_Rect area)
{
    char label[GBAR89_LABEL_TEXT_MAX + 32];
    int text_w;
    int text_h;
    int x;
    int y;
    int pad;
    int shadow;

    if ((m->flags & GBAR89_FLAG_DRAW_LABEL) == 0) {
        return;
    }
    if (m->label_mode == GBAR89_LABEL_NONE) {
        return;
    }
    if (ops == 0 || ops->draw_text == 0) {
        return;
    }
    gbar89_build_label(m, label, (int)sizeof(label));
    if (label[0] == '\0') {
        return;
    }

    text_w = 0;
    text_h = 0;
    if (gbar89_ops_measure_text(ops, label, &text_w, &text_h) == 0) {
        text_w = gbar89_string_length(label) * 6;
        text_h = 8;
    }
    if (text_w < 0) {
        text_w = 0;
    }
    if (text_h < 0) {
        text_h = 0;
    }

    pad = m->style.label_padding;
    if (m->label_anchor == GBAR89_LABEL_ANCHOR_LEFT) {
        x = area.x + pad;
    } else if (m->label_anchor == GBAR89_LABEL_ANCHOR_RIGHT) {
        x = area.x + area.w - text_w - pad;
    } else if (m->label_anchor == GBAR89_LABEL_ANCHOR_OUTSIDE_RIGHT) {
        x = area.x + area.w + pad;
    } else {
        x = area.x + (area.w - text_w) / 2;
    }
    y = area.y + (area.h - text_h) / 2;

    shadow = m->style.label_shadow_offset;
    if (shadow > 0 && m->style.label_shadow_color != 0UL) {
        gbar89_ops_text(ops, x + shadow, y + shadow, label,
                        m->style.label_shadow_color);
    }
    gbar89_ops_text(ops, x, y, label, m->style.label_color);
}

void gbar89_draw(const GBar89_Meter *meter, const GBar89_RenderOps *ops)
{
    GBar89_Meter m;
    GBar89_Rect inner;
    long value_for_draw;
    long lag_for_draw;
    unsigned long fill_color;

    if (meter == 0 || ops == 0 || ops->draw_rect == 0) {
        return;
    }

    m = *meter;
    gbar89_sanitize_meter(&m);

    inner = gbar89_inner_rect(&m);
    if (gbar89_rect_is_empty(inner) != 0) {
        return;
    }

    if ((m.flags & GBAR89_FLAG_DRAW_BACKGROUND) != 0) {
        gbar89_ops_rect(ops, m.x, m.y, m.w, m.h, m.style.background_color);
        gbar89_ops_rect(ops, inner.x, inner.y, inner.w, inner.h,
                        m.style.track_color);
    }

    if ((m.flags & GBAR89_FLAG_DRAW_BORDER) != 0) {
        gbar89_draw_border(&m, ops);
    }

    fill_color = gbar89_fill_color_for_state(&m);

    if ((m.flags & GBAR89_FLAG_INDETERMINATE) != 0) {
        gbar89_draw_indeterminate(&m, ops, inner, fill_color);
        gbar89_draw_markers(&m, ops, inner);
        gbar89_draw_label(&m, ops, inner);
        return;
    }

    value_for_draw = gbar89_effective_draw_value(&m, m.visual_value);
    lag_for_draw = gbar89_effective_draw_value(&m, m.lag_value);

    if ((m.flags & GBAR89_FLAG_DAMAGE_LAG) != 0) {
        gbar89_draw_value_fill(&m, ops, inner, lag_for_draw,
                               m.direction, m.style.lag_color);
    }

    if ((m.flags & GBAR89_FLAG_DRAW_FILL) != 0) {
        gbar89_draw_value_fill(&m, ops, inner, value_for_draw,
                               m.direction, fill_color);
    }

    if ((m.flags & GBAR89_FLAG_DRAW_VALUE_OVERLAY) != 0) {
        gbar89_draw_overlay_fill(&m, ops, inner);
    }

    gbar89_draw_markers(&m, ops, inner);
    gbar89_draw_layer_pips(&m, ops, inner);
    gbar89_draw_caps(&m, ops, inner);
    gbar89_draw_label(&m, ops, inner);
}

int gbar89_get_outer_rect(const GBar89_Meter *meter, GBar89_Rect *out_rect)
{
    GBar89_Meter m;

    if (meter == 0 || out_rect == 0) {
        return 0;
    }
    m = *meter;
    gbar89_sanitize_meter(&m);
    out_rect->x = m.x;
    out_rect->y = m.y;
    out_rect->w = m.w;
    out_rect->h = m.h;
    return 1;
}

int gbar89_get_inner_rect(const GBar89_Meter *meter, GBar89_Rect *out_rect)
{
    GBar89_Meter m;

    if (meter == 0 || out_rect == 0) {
        return 0;
    }
    m = *meter;
    gbar89_sanitize_meter(&m);
    *out_rect = gbar89_inner_rect(&m);
    return gbar89_rect_is_empty(*out_rect) == 0;
}

int gbar89_get_fill_rect(const GBar89_Meter *meter, GBar89_Rect *out_rect)
{
    GBar89_Meter m;
    GBar89_Rect inner;
    long value;
    long draw_min;
    long draw_max;

    if (meter == 0 || out_rect == 0) {
        return 0;
    }
    m = *meter;
    gbar89_sanitize_meter(&m);
    inner = gbar89_inner_rect(&m);
    if (gbar89_rect_is_empty(inner) != 0) {
        out_rect->x = inner.x;
        out_rect->y = inner.y;
        out_rect->w = 0;
        out_rect->h = 0;
        return 0;
    }
    value = gbar89_effective_draw_value(&m, m.visual_value);
    draw_min = m.min_value;
    draw_max = m.max_value;
    if ((m.flags & GBAR89_FLAG_LAYERED) != 0 && m.layer_size > 0L) {
        draw_max = draw_min + m.layer_size;
    }
    if ((m.flags & GBAR89_FLAG_LAYERED) == 0 &&
        (m.mode == GBAR89_MODE_RANGE ||
         m.mode == GBAR89_MODE_SYMMETRICAL)) {
        long start;
        start = m.mode == GBAR89_MODE_RANGE ?
                m.start_visual_value : m.symmetry_origin;
        *out_rect = gbar89_range_value_rect(inner, m.direction, start, value,
                                            draw_min, draw_max);
    } else {
        *out_rect = gbar89_value_rect(inner, m.direction, value,
                                      draw_min, draw_max);
    }
    return gbar89_rect_is_empty(*out_rect) == 0;
}

int gbar89_get_range_rect(const GBar89_Meter *meter, GBar89_Rect *out_rect)
{
    GBar89_Meter m;
    GBar89_Rect inner;

    if (meter == 0 || out_rect == 0) {
        return 0;
    }
    m = *meter;
    gbar89_sanitize_meter(&m);
    inner = gbar89_inner_rect(&m);
    if (gbar89_rect_is_empty(inner) != 0) {
        *out_rect = inner;
        return 0;
    }
    *out_rect = gbar89_range_value_rect(inner, m.direction,
                                        m.start_visual_value,
                                        m.visual_value,
                                        m.min_value, m.max_value);
    return gbar89_rect_is_empty(*out_rect) == 0;
}

void gbar89_measure(const GBar89_Meter *meter, int *out_w, int *out_h)
{
    if (out_w != 0) {
        *out_w = 0;
    }
    if (out_h != 0) {
        *out_h = 0;
    }
    if (meter == 0) {
        return;
    }
    if (out_w != 0) {
        *out_w = meter->w;
    }
    if (out_h != 0) {
        *out_h = meter->h;
    }
}

void gbar89_preset_health(GBar89_Meter *m)
{
    if (m == 0) {
        return;
    }
    gbar89_init(m);
    m->flags = GBAR89_FLAG_DEFAULTS |
               GBAR89_FLAG_DAMAGE_LAG |
               GBAR89_FLAG_AUTO_STATE |
               GBAR89_FLAG_DRAW_MARKERS;
    m->style.border_size = 2;
    m->style.marker_size = 1;
    m->style.padding_left = 3;
    m->style.padding_top = 3;
    m->style.padding_right = 3;
    m->style.padding_bottom = 3;
    m->visual_speed_per_second = 180;
    m->lag_speed_per_second = 70;
    gbar89_apply_theme(m, GBAR89_THEME_HEALTH);
}

void gbar89_preset_progress(GBar89_Meter *m)
{
    if (m == 0) {
        return;
    }
    gbar89_init(m);
    m->flags = GBAR89_FLAG_DEFAULTS | GBAR89_FLAG_DRAW_PATTERN;
    m->state = GBAR89_STATE_SHIELDED;
    gbar89_apply_theme(m, GBAR89_THEME_PROGRESS);
    m->style.border_size = 1;
    m->style.padding_left = 2;
    m->style.padding_top = 2;
    m->style.padding_right = 2;
    m->style.padding_bottom = 2;
    gbar89_set_pattern(m, GBAR89_PATTERN_VERTICAL_STRIPES, 12, 2);
}

void gbar89_preset_stamina(GBar89_Meter *m)
{
    if (m == 0) {
        return;
    }
    gbar89_init(m);
    m->flags = GBAR89_FLAG_DEFAULTS | GBAR89_FLAG_DRAW_CAPS;
    m->style.fill_color = GBAR89_RGBA(81, 197, 143, 255);
    m->style.fill_high_color = m->style.fill_color;
    m->style.fill_mid_color = GBAR89_RGBA(180, 205, 88, 255);
    m->style.fill_low_color = GBAR89_RGBA(225, 152, 54, 255);
    m->visual_speed_per_second = 260;
}

void gbar89_preset_boss_layered(GBar89_Meter *m, int layers,
                                long layer_size)
{
    if (m == 0) {
        return;
    }
    gbar89_init(m);
    gbar89_set_layers(m, layers, layer_size);
    m->flags |= GBAR89_FLAG_DRAW_LAYER_PIPS |
                GBAR89_FLAG_DAMAGE_LAG |
                GBAR89_FLAG_DRAW_PATTERN;
    m->style.border_size = 2;
    m->style.padding_left = 2;
    m->style.padding_top = 2;
    m->style.padding_right = 2;
    m->style.padding_bottom = 2;
    m->style.fill_color = GBAR89_RGBA(220, 67, 79, 255);
    m->style.fill_high_color = m->style.fill_color;
    m->style.lag_color = GBAR89_RGBA(247, 174, 69, 255);
    gbar89_set_pattern(m, GBAR89_PATTERN_TICKS, 14, 2);
    gbar89_apply_theme(m, GBAR89_THEME_BOSS);
}

void gbar89_preset_armor_overlay(GBar89_Meter *m)
{
    if (m == 0) {
        return;
    }
    gbar89_preset_health(m);
    m->flags |= GBAR89_FLAG_DRAW_VALUE_OVERLAY;
    m->style.overlay_color = GBAR89_RGBA(65, 144, 230, 255);
    m->overlay_direction = GBAR89_DIR_RIGHT_TO_LEFT;
}

void gbar89_preset_segmented(GBar89_Meter *m, int segments)
{
    if (m == 0) {
        return;
    }
    gbar89_init(m);
    m->flags = GBAR89_FLAG_DEFAULTS |
               GBAR89_FLAG_SEGMENTED |
               GBAR89_FLAG_DRAW_MARKERS;
    gbar89_set_segments(m, segments, 3);
}

void gbar89_preset_task_progress(GBar89_Meter *m)
{
    if (m == 0) {
        return;
    }
    gbar89_preset_progress(m);
    gbar89_set_label_mode(m, GBAR89_LABEL_TASK);
    gbar89_set_indeterminate(m, 0L, 350L, 300);
}


static long gbar89_new_task_id(void)
{
    long id;

    id = gbar89_next_task_id;
    if (gbar89_next_task_id >= LONG_MAX) {
        gbar89_next_task_id = 1L;
    } else {
        gbar89_next_task_id += 1L;
    }
    return id;
}

void gbar89_task_init(GBar89_Task *task, long total)
{
    if (task == 0) {
        return;
    }
    task->id = gbar89_new_task_id();
    task->completed = 0L;
    task->total = total;
    task->initial = 0L;
    task->elapsed_ms = 0L;
    task->eta_ms = 0L;
    task->rate_per_second = 0L;
    task->refresh_interval_ms = 100L;
    task->refresh_accum_ms = 100L;
    task->flags = GBAR89_TASK_FLAG_STARTED | GBAR89_TASK_FLAG_VISIBLE;
    task->description[0] = '\0';
    task->postfix[0] = '\0';
    if (total <= 0L) {
        task->total = 0L;
        task->flags |= GBAR89_TASK_FLAG_INDETERMINATE;
    }
}

void gbar89_task_set_description(GBar89_Task *task, const char *text)
{
    if (task == 0) {
        return;
    }
    gbar89_copy_string(task->description, GBAR89_TASK_TEXT_MAX, text);
}

void gbar89_task_set_postfix(GBar89_Task *task, const char *text)
{
    if (task == 0) {
        return;
    }
    gbar89_copy_string(task->postfix, GBAR89_TASK_TEXT_MAX, text);
}

void gbar89_task_set_total(GBar89_Task *task, long total)
{
    if (task == 0) {
        return;
    }
    if (total <= 0L) {
        task->total = 0L;
        task->eta_ms = 0L;
        task->flags |= GBAR89_TASK_FLAG_INDETERMINATE;
        task->flags &= ~GBAR89_TASK_FLAG_FINISHED;
        return;
    }
    task->total = total;
    task->flags &= ~GBAR89_TASK_FLAG_INDETERMINATE;
    if (task->completed > task->total) {
        task->completed = task->total;
    }
    if (task->completed >= task->total) {
        task->flags |= GBAR89_TASK_FLAG_FINISHED;
        task->eta_ms = 0L;
    } else {
        task->flags &= ~GBAR89_TASK_FLAG_FINISHED;
    }
}

void gbar89_task_set_completed(GBar89_Task *task, long completed)
{
    if (task == 0) {
        return;
    }
    if (completed < 0L) {
        completed = 0L;
    }
    if (task->total > 0L && completed > task->total) {
        completed = task->total;
    }
    task->completed = completed;
    if (task->total > 0L) {
        if (task->completed >= task->total) {
            task->flags |= GBAR89_TASK_FLAG_FINISHED;
            task->eta_ms = 0L;
        } else {
            task->flags &= ~GBAR89_TASK_FLAG_FINISHED;
        }
    }
}

void gbar89_task_advance(GBar89_Task *task, long amount)
{
    long next;

    if (task == 0) {
        return;
    }
    next = task->completed;
    if (amount > 0L && next > LONG_MAX - amount) {
        next = LONG_MAX;
    } else if (amount < 0L && next < -amount) {
        next = 0L;
    } else {
        next += amount;
    }
    gbar89_task_set_completed(task, next);
}

void gbar89_task_tick(GBar89_Task *task, long dt_ms)
{
    long done;
    long remaining;

    if (task == 0) {
        return;
    }
    if (dt_ms <= 0L) {
        return;
    }
    if ((task->flags & GBAR89_TASK_FLAG_DISABLED) != 0) {
        return;
    }
    if (dt_ms > 1000000L) {
        dt_ms = 1000000L;
    }
    if (task->elapsed_ms > LONG_MAX - dt_ms) {
        task->elapsed_ms = LONG_MAX;
    } else {
        task->elapsed_ms += dt_ms;
    }
    if (task->completed < task->initial) {
        done = 0L;
    } else {
        done = task->completed - task->initial;
    }
    if (task->elapsed_ms > 0L && done > 0L) {
        task->rate_per_second = gbar89_mul_div_round_clamped(done, 1000L,
                                                             task->elapsed_ms,
                                                             LONG_MAX);
    } else {
        task->rate_per_second = 0L;
    }
    if (task->total <= 0L) {
        task->eta_ms = 0L;
        task->flags |= GBAR89_TASK_FLAG_INDETERMINATE;
        return;
    }
    task->flags &= ~GBAR89_TASK_FLAG_INDETERMINATE;
    if (task->completed >= task->total) {
        task->completed = task->total;
        task->eta_ms = 0L;
        task->flags |= GBAR89_TASK_FLAG_FINISHED;
        return;
    }
    task->flags &= ~GBAR89_TASK_FLAG_FINISHED;
    remaining = task->total - task->completed;
    if (task->rate_per_second > 0L) {
        task->eta_ms = gbar89_mul_div_round_clamped(remaining, 1000L,
                                                    task->rate_per_second,
                                                    LONG_MAX);
    } else {
        task->eta_ms = 0L;
    }
}

int gbar89_task_should_refresh(GBar89_Task *task, long dt_ms)
{
    if (task == 0) {
        return 0;
    }
    if ((task->flags & GBAR89_TASK_FLAG_DISABLED) != 0) {
        return 0;
    }
    if ((task->flags & GBAR89_TASK_FLAG_FINISHED) != 0) {
        return 1;
    }
    if (task->refresh_interval_ms <= 0L) {
        return 1;
    }
    if (dt_ms < 0L) {
        dt_ms = 0L;
    }
    if (dt_ms > 1000000L) {
        dt_ms = 1000000L;
    }
    if (task->refresh_accum_ms > LONG_MAX - dt_ms) {
        task->refresh_accum_ms = task->refresh_interval_ms;
    } else {
        task->refresh_accum_ms += dt_ms;
    }
    if (task->refresh_accum_ms >= task->refresh_interval_ms) {
        task->refresh_accum_ms = 0L;
        return 1;
    }
    return 0;
}

long gbar89_task_percent1000(const GBar89_Task *task)
{
    if (task == 0) {
        return 0L;
    }
    if (task->total <= 0L) {
        return 0L;
    }
    return gbar89_percent1000(task->completed, 0L, task->total);
}

void gbar89_meter_from_task(GBar89_Meter *meter, const GBar89_Task *task)
{
    if (meter == 0 || task == 0) {
        return;
    }
    if (task->total <= 0L) {
        gbar89_set_range(meter, 0L, 1000L);
        gbar89_set_value(meter, 0L);
        gbar89_set_visual_value(meter, 0L);
        meter->flags |= GBAR89_FLAG_INDETERMINATE;
    } else {
        gbar89_set_range(meter, 0L, task->total);
        gbar89_set_value(meter, task->completed);
        gbar89_set_visual_value(meter, task->completed);
        meter->flags &= ~GBAR89_FLAG_INDETERMINATE;
    }
    if ((task->flags & GBAR89_TASK_FLAG_FINISHED) != 0) {
        meter->state = GBAR89_STATE_FINE;
        meter->style.fill_color = meter->style.finished_color;
        meter->style.fill_high_color = meter->style.finished_color;
    }
    gbar89_set_label_mode(meter, GBAR89_LABEL_TASK);
    gbar89_set_label_text(meter, task->description);
}

static int gbar89_append_long_text(char *out, int out_size, int *pos,
                                   long value)
{
    char tmp[32];

    sprintf(tmp, "%ld", value);
    return gbar89_append_string(out, out_size, pos, tmp);
}

int gbar89_format_time_ms(long ms, char *out, int out_size)
{
    long seconds;
    long minutes;
    long hours;
    char tmp[40];

    if (out == 0 || out_size <= 0) {
        return GBAR89_FORMAT_TRUNCATED;
    }
    if (ms < 0L) {
        ms = 0L;
    }
    seconds = ms / 1000L;
    hours = seconds / 3600L;
    minutes = (seconds / 60L) % 60L;
    seconds = seconds % 60L;
    if (hours > 0L) {
        sprintf(tmp, "%ld:%02ld:%02ld", hours, minutes, seconds);
    } else {
        sprintf(tmp, "%02ld:%02ld", minutes, seconds);
    }
    if ((int)gbar89_string_length(tmp) >= out_size) {
        gbar89_copy_string(out, out_size, tmp);
        return GBAR89_FORMAT_TRUNCATED;
    }
    gbar89_copy_string(out, out_size, tmp);
    return GBAR89_FORMAT_OK;
}

int gbar89_format_meter_ascii(const GBar89_Meter *meter, char *out,
                              int out_size, int bar_width)
{
    GBar89_Meter m;
    long p;
    long p0;
    long p1;
    int i;
    int pos;
    int filled;
    int active;
    int ok;
    int ind_start;
    int ind_size;

    if (out == 0 || out_size <= 0) {
        return GBAR89_FORMAT_TRUNCATED;
    }
    out[0] = '\0';
    if (meter == 0) {
        return GBAR89_FORMAT_TRUNCATED;
    }
    m = *meter;
    gbar89_sanitize_meter(&m);
    if (bar_width < 1) {
        bar_width = 1;
    }
    if (bar_width > 256) {
        bar_width = 256;
    }

    pos = 0;
    ok = GBAR89_FORMAT_OK;
    if (m.label_text[0] != '\0') {
        if (gbar89_append_string(out, out_size, &pos, m.label_text) ==
            GBAR89_FORMAT_TRUNCATED) {
            ok = GBAR89_FORMAT_TRUNCATED;
        }
        if (gbar89_append_char(out, out_size, &pos, ' ') ==
            GBAR89_FORMAT_TRUNCATED) {
            ok = GBAR89_FORMAT_TRUNCATED;
        }
    }
    if (gbar89_append_char(out, out_size, &pos, '[') ==
        GBAR89_FORMAT_TRUNCATED) {
        ok = GBAR89_FORMAT_TRUNCATED;
    }

    p = gbar89_percent1000(m.visual_value, m.min_value, m.max_value);
    p0 = 0L;
    p1 = p;
    if (m.mode == GBAR89_MODE_RANGE) {
        p0 = gbar89_percent1000(m.start_visual_value, m.min_value,
                                m.max_value);
        p1 = p;
        if (p0 > p1) {
            long t;
            t = p0;
            p0 = p1;
            p1 = t;
        }
    } else if (m.mode == GBAR89_MODE_SYMMETRICAL) {
        p0 = gbar89_percent1000(m.symmetry_origin, m.min_value,
                                m.max_value);
        p1 = p;
        if (p0 > p1) {
            long st;
            st = p0;
            p0 = p1;
            p1 = st;
        }
    }

    filled = (int)gbar89_mul_div_round_clamped((long)bar_width, p,
                                               1000L, (long)bar_width);
    ind_size = (int)gbar89_mul_div_round_clamped((long)bar_width,
                                                 (long)m.indeterminate_block_percent,
                                                 1000L, (long)bar_width);
    if (ind_size < 1) {
        ind_size = 1;
    }
    if ((m.flags & GBAR89_FLAG_INDETERMINATE) != 0) {
        ind_start = (int)gbar89_mul_div_round_clamped((long)(bar_width + ind_size),
                                                      m.indeterminate_phase,
                                                      1000L,
                                                      (long)(bar_width + ind_size));
        ind_start -= ind_size;
    } else {
        ind_start = 0;
    }

    for (i = 0; i < bar_width; ++i) {
        active = 0;
        if ((m.flags & GBAR89_FLAG_INDETERMINATE) != 0) {
            if (i >= ind_start && i < ind_start + ind_size) {
                active = 1;
            }
        } else if (m.mode == GBAR89_MODE_RANGE ||
                   m.mode == GBAR89_MODE_SYMMETRICAL) {
            long cell_p0;
            long cell_p1;
            cell_p0 = (1000L * (long)i) / (long)bar_width;
            cell_p1 = (1000L * (long)(i + 1)) / (long)bar_width;
            if (cell_p1 > p0 && cell_p0 < p1) {
                active = 1;
            }
        } else if (i < filled) {
            active = 1;
        }
        if (gbar89_append_char(out, out_size, &pos,
                               active != 0 ? '#' : '-') ==
            GBAR89_FORMAT_TRUNCATED) {
            ok = GBAR89_FORMAT_TRUNCATED;
        }
    }

    if (gbar89_append_string(out, out_size, &pos, "] ") ==
        GBAR89_FORMAT_TRUNCATED) {
        ok = GBAR89_FORMAT_TRUNCATED;
    }
    if ((m.flags & GBAR89_FLAG_INDETERMINATE) != 0) {
        if (gbar89_append_string(out, out_size, &pos, "...") ==
            GBAR89_FORMAT_TRUNCATED) {
            ok = GBAR89_FORMAT_TRUNCATED;
        }
    } else {
        char tmp[32];
        sprintf(tmp, "%ld%%", (p + 5L) / 10L);
        if (gbar89_append_string(out, out_size, &pos, tmp) ==
            GBAR89_FORMAT_TRUNCATED) {
            ok = GBAR89_FORMAT_TRUNCATED;
        }
        if (m.label_mode == GBAR89_LABEL_VALUE ||
            m.label_mode == GBAR89_LABEL_VALUE_MAX ||
            m.label_mode == GBAR89_LABEL_TASK) {
            if (gbar89_append_char(out, out_size, &pos, ' ') ==
                GBAR89_FORMAT_TRUNCATED) {
                ok = GBAR89_FORMAT_TRUNCATED;
            }
            if (gbar89_append_long_text(out, out_size, &pos,
                                        m.visual_value) ==
                GBAR89_FORMAT_TRUNCATED) {
                ok = GBAR89_FORMAT_TRUNCATED;
            }
            if (gbar89_append_char(out, out_size, &pos, '/') ==
                GBAR89_FORMAT_TRUNCATED) {
                ok = GBAR89_FORMAT_TRUNCATED;
            }
            if (gbar89_append_long_text(out, out_size, &pos,
                                        m.max_value) ==
                GBAR89_FORMAT_TRUNCATED) {
                ok = GBAR89_FORMAT_TRUNCATED;
            }
            if (m.unit_text[0] != '\0') {
                if (gbar89_append_char(out, out_size, &pos, ' ') ==
                    GBAR89_FORMAT_TRUNCATED) {
                    ok = GBAR89_FORMAT_TRUNCATED;
                }
                if (gbar89_append_string(out, out_size, &pos,
                                         m.unit_text) ==
                    GBAR89_FORMAT_TRUNCATED) {
                    ok = GBAR89_FORMAT_TRUNCATED;
                }
            }
        }
    }
    return ok;
}

int gbar89_format_task_ascii(const GBar89_Task *task, char *out,
                             int out_size, int bar_width)
{
    GBar89_Meter meter;
    char elapsed[40];
    char eta[40];
    char tmp[80];
    int pos;
    int ok;

    if (out == 0 || out_size <= 0) {
        return GBAR89_FORMAT_TRUNCATED;
    }
    out[0] = '\0';
    if (task == 0) {
        return GBAR89_FORMAT_TRUNCATED;
    }

    gbar89_preset_task_progress(&meter);
    gbar89_meter_from_task(&meter, task);
    if ((task->flags & GBAR89_TASK_FLAG_INDETERMINATE) != 0) {
        meter.flags |= GBAR89_FLAG_INDETERMINATE;
        meter.indeterminate_phase = (task->elapsed_ms / 100L) % 1000L;
    }
    if (task->description[0] != '\0') {
        gbar89_set_label_text(&meter, task->description);
    }
    ok = gbar89_format_meter_ascii(&meter, out, out_size, bar_width);

    pos = gbar89_string_length(out);
    if (gbar89_append_string(out, out_size, &pos, " [") ==
        GBAR89_FORMAT_TRUNCATED) {
        ok = GBAR89_FORMAT_TRUNCATED;
    }
    if (gbar89_format_time_ms(task->elapsed_ms, elapsed,
                              (int)sizeof(elapsed)) ==
        GBAR89_FORMAT_TRUNCATED) {
        ok = GBAR89_FORMAT_TRUNCATED;
    }
    if (gbar89_append_string(out, out_size, &pos, elapsed) ==
        GBAR89_FORMAT_TRUNCATED) {
        ok = GBAR89_FORMAT_TRUNCATED;
    }
    if (task->total > 0L && (task->flags & GBAR89_TASK_FLAG_FINISHED) == 0 &&
        task->eta_ms > 0L) {
        if (gbar89_format_time_ms(task->eta_ms, eta,
                                  (int)sizeof(eta)) ==
            GBAR89_FORMAT_TRUNCATED) {
            ok = GBAR89_FORMAT_TRUNCATED;
        }
        if (gbar89_append_string(out, out_size, &pos, "<") ==
            GBAR89_FORMAT_TRUNCATED) {
            ok = GBAR89_FORMAT_TRUNCATED;
        }
        if (gbar89_append_string(out, out_size, &pos, eta) ==
            GBAR89_FORMAT_TRUNCATED) {
            ok = GBAR89_FORMAT_TRUNCATED;
        }
    }
    if (task->rate_per_second > 0L) {
        sprintf(tmp, ", %ld/s", task->rate_per_second);
        if (gbar89_append_string(out, out_size, &pos, tmp) ==
            GBAR89_FORMAT_TRUNCATED) {
            ok = GBAR89_FORMAT_TRUNCATED;
        }
    }
    if (task->postfix[0] != '\0') {
        if (gbar89_append_string(out, out_size, &pos, ", ") ==
            GBAR89_FORMAT_TRUNCATED) {
            ok = GBAR89_FORMAT_TRUNCATED;
        }
        if (gbar89_append_string(out, out_size, &pos, task->postfix) ==
            GBAR89_FORMAT_TRUNCATED) {
            ok = GBAR89_FORMAT_TRUNCATED;
        }
    }
    if (gbar89_append_char(out, out_size, &pos, ']') ==
        GBAR89_FORMAT_TRUNCATED) {
        ok = GBAR89_FORMAT_TRUNCATED;
    }
    return ok;
}

void gbar89_command_buffer_init(GBar89_CommandBuffer *buffer)
{
    if (buffer == 0) {
        return;
    }
    buffer->command_count = 0;
    buffer->vertex_count = 0;
    buffer->index_count = 0;
    buffer->text_count = 0;
    buffer->overflow = 0;
}

static GBar89_Command *gbar89_cb_push(GBar89_CommandBuffer *buffer,
                                      int type)
{
    GBar89_Command *cmd;
    int i;

    if (buffer == 0) {
        return 0;
    }
    if (buffer->command_count >= GBAR89_COMMAND_BUFFER_MAX_COMMANDS) {
        buffer->overflow = 1;
        return 0;
    }
    cmd = &buffer->commands[buffer->command_count];
    buffer->command_count += 1;
    cmd->type = type;
    for (i = 0; i < 12; ++i) {
        cmd->args[i] = 0;
    }
    cmd->rgba = 0UL;
    cmd->vertex_offset = 0;
    cmd->vertex_count = 0;
    cmd->index_offset = 0;
    cmd->index_count = 0;
    cmd->text_offset = 0;
    cmd->text_length = 0;
    return cmd;
}

static void gbar89_cb_draw_rect(void *user, int x, int y, int w, int h,
                                unsigned long rgba)
{
    GBar89_CommandBuffer *buffer;
    GBar89_Command *cmd;

    buffer = (GBar89_CommandBuffer *)user;
    cmd = gbar89_cb_push(buffer, GBAR89_CMD_RECT);
    if (cmd == 0) {
        return;
    }
    cmd->args[0] = x;
    cmd->args[1] = y;
    cmd->args[2] = w;
    cmd->args[3] = h;
    cmd->rgba = rgba;
}

static void gbar89_cb_draw_line(void *user, int x1, int y1, int x2, int y2,
                                unsigned long rgba)
{
    GBar89_CommandBuffer *buffer;
    GBar89_Command *cmd;

    buffer = (GBar89_CommandBuffer *)user;
    cmd = gbar89_cb_push(buffer, GBAR89_CMD_LINE);
    if (cmd == 0) {
        return;
    }
    cmd->args[0] = x1;
    cmd->args[1] = y1;
    cmd->args[2] = x2;
    cmd->args[3] = y2;
    cmd->rgba = rgba;
}

static void gbar89_cb_draw_sprite(void *user, int sprite_id,
                                  int sx, int sy, int sw, int sh,
                                  int dx, int dy, int dw, int dh,
                                  unsigned long tint_rgba)
{
    GBar89_CommandBuffer *buffer;
    GBar89_Command *cmd;

    buffer = (GBar89_CommandBuffer *)user;
    cmd = gbar89_cb_push(buffer, GBAR89_CMD_SPRITE);
    if (cmd == 0) {
        return;
    }
    cmd->args[0] = sprite_id;
    cmd->args[1] = sx;
    cmd->args[2] = sy;
    cmd->args[3] = sw;
    cmd->args[4] = sh;
    cmd->args[5] = dx;
    cmd->args[6] = dy;
    cmd->args[7] = dw;
    cmd->args[8] = dh;
    cmd->rgba = tint_rgba;
}

static void gbar89_cb_draw_triangles(void *user,
                                     const GBar89_Vertex *vertices,
                                     int vertex_count,
                                     const int *indices,
                                     int index_count,
                                     int sprite_id)
{
    GBar89_CommandBuffer *buffer;
    GBar89_Command *cmd;
    int i;

    buffer = (GBar89_CommandBuffer *)user;
    if (buffer == 0) {
        return;
    }
    if (vertex_count < 0 || index_count < 0) {
        buffer->overflow = 1;
        return;
    }
    if (vertices == 0 && vertex_count > 0) {
        buffer->overflow = 1;
        return;
    }
    if (indices == 0 && index_count > 0) {
        buffer->overflow = 1;
        return;
    }
    if (buffer->vertex_count + vertex_count >
        GBAR89_COMMAND_BUFFER_MAX_VERTICES) {
        buffer->overflow = 1;
        return;
    }
    if (buffer->index_count + index_count >
        GBAR89_COMMAND_BUFFER_MAX_INDICES) {
        buffer->overflow = 1;
        return;
    }

    cmd = gbar89_cb_push(buffer, GBAR89_CMD_TRIANGLES);
    if (cmd == 0) {
        return;
    }
    cmd->args[0] = sprite_id;
    cmd->vertex_offset = buffer->vertex_count;
    cmd->vertex_count = vertex_count;
    cmd->index_offset = buffer->index_count;
    cmd->index_count = index_count;

    for (i = 0; i < vertex_count; ++i) {
        buffer->vertices[buffer->vertex_count + i] = vertices[i];
    }
    for (i = 0; i < index_count; ++i) {
        buffer->indices[buffer->index_count + i] = indices[i];
    }
    buffer->vertex_count += vertex_count;
    buffer->index_count += index_count;
}

static void gbar89_cb_push_clip(void *user, int x, int y, int w, int h)
{
    GBar89_CommandBuffer *buffer;
    GBar89_Command *cmd;

    buffer = (GBar89_CommandBuffer *)user;
    cmd = gbar89_cb_push(buffer, GBAR89_CMD_PUSH_CLIP);
    if (cmd == 0) {
        return;
    }
    cmd->args[0] = x;
    cmd->args[1] = y;
    cmd->args[2] = w;
    cmd->args[3] = h;
}

static void gbar89_cb_pop_clip(void *user)
{
    GBar89_CommandBuffer *buffer;
    GBar89_Command *cmd;

    buffer = (GBar89_CommandBuffer *)user;
    cmd = gbar89_cb_push(buffer, GBAR89_CMD_POP_CLIP);
    if (cmd == 0) {
        return;
    }
}

static void gbar89_cb_draw_text(void *user, int x, int y,
                                  const char *text, unsigned long rgba)
{
    GBar89_CommandBuffer *buffer;
    GBar89_Command *cmd;
    int len;
    int i;

    buffer = (GBar89_CommandBuffer *)user;
    if (buffer == 0 || text == 0) {
        return;
    }
    len = gbar89_string_length(text);
    if (len <= 0) {
        return;
    }
    if (buffer->text_count + len + 1 > GBAR89_COMMAND_BUFFER_MAX_TEXT) {
        buffer->overflow = 1;
        return;
    }
    cmd = gbar89_cb_push(buffer, GBAR89_CMD_TEXT);
    if (cmd == 0) {
        return;
    }
    cmd->args[0] = x;
    cmd->args[1] = y;
    cmd->rgba = rgba;
    cmd->text_offset = buffer->text_count;
    cmd->text_length = len;
    for (i = 0; i < len; ++i) {
        buffer->text[buffer->text_count + i] = text[i];
    }
    buffer->text[buffer->text_count + len] = '\0';
    buffer->text_count += len + 1;
}

GBar89_RenderOps gbar89_command_buffer_make_ops(GBar89_CommandBuffer *buffer)
{
    GBar89_RenderOps ops;

    ops.user = buffer;
    ops.draw_rect = gbar89_cb_draw_rect;
    ops.draw_line = gbar89_cb_draw_line;
    ops.draw_sprite = gbar89_cb_draw_sprite;
    ops.draw_triangles = gbar89_cb_draw_triangles;
    ops.push_clip = gbar89_cb_push_clip;
    ops.pop_clip = gbar89_cb_pop_clip;
    ops.draw_text = gbar89_cb_draw_text;
    ops.measure_text = 0;
    return ops;
}

void gbar89_command_buffer_replay(const GBar89_CommandBuffer *buffer,
                                  const GBar89_RenderOps *ops)
{
    int i;
    const GBar89_Command *cmd;

    if (buffer == 0 || ops == 0) {
        return;
    }
    for (i = 0; i < buffer->command_count; ++i) {
        cmd = &buffer->commands[i];
        if (cmd->type == GBAR89_CMD_RECT) {
            if (ops->draw_rect != 0) {
                ops->draw_rect(ops->user,
                               cmd->args[0], cmd->args[1],
                               cmd->args[2], cmd->args[3],
                               cmd->rgba);
            }
        } else if (cmd->type == GBAR89_CMD_LINE) {
            if (ops->draw_line != 0) {
                ops->draw_line(ops->user,
                               cmd->args[0], cmd->args[1],
                               cmd->args[2], cmd->args[3],
                               cmd->rgba);
            }
        } else if (cmd->type == GBAR89_CMD_SPRITE) {
            if (ops->draw_sprite != 0) {
                ops->draw_sprite(ops->user,
                                 cmd->args[0],
                                 cmd->args[1], cmd->args[2],
                                 cmd->args[3], cmd->args[4],
                                 cmd->args[5], cmd->args[6],
                                 cmd->args[7], cmd->args[8],
                                 cmd->rgba);
            }
        } else if (cmd->type == GBAR89_CMD_TRIANGLES) {
            if (ops->draw_triangles != 0) {
                ops->draw_triangles(ops->user,
                                    &buffer->vertices[cmd->vertex_offset],
                                    cmd->vertex_count,
                                    &buffer->indices[cmd->index_offset],
                                    cmd->index_count,
                                    cmd->args[0]);
            }
        } else if (cmd->type == GBAR89_CMD_PUSH_CLIP) {
            if (ops->push_clip != 0) {
                ops->push_clip(ops->user,
                               cmd->args[0], cmd->args[1],
                               cmd->args[2], cmd->args[3]);
            }
        } else if (cmd->type == GBAR89_CMD_POP_CLIP) {
            if (ops->pop_clip != 0) {
                ops->pop_clip(ops->user);
            }
        } else if (cmd->type == GBAR89_CMD_TEXT) {
            if (ops->draw_text != 0 &&
                cmd->text_offset >= 0 &&
                cmd->text_offset < buffer->text_count) {
                ops->draw_text(ops->user,
                               cmd->args[0], cmd->args[1],
                               &buffer->text[cmd->text_offset],
                               cmd->rgba);
            }
        }
    }
}

int gbar89_command_buffer_overflowed(const GBar89_CommandBuffer *buffer)
{
    if (buffer == 0) {
        return 1;
    }
    return buffer->overflow != 0;
}
