#include "../include/graphicscale89.h"

static gs89_s32 gs89_clamp_dim(gs89_s32 v)
{
    if (v < 1) return 1;
    if (v > GS89_MAX_DIM) return GS89_MAX_DIM;
    return v;
}

static gs89_s32 gs89_mul_q16(gs89_s32 value, gs89_s32 q16)
{
    gs89_s32 whole;
    gs89_s32 frac;
    gs89_s32 a;
    gs89_s32 b;
    if (value <= 0 || q16 <= 0) return 0;
    if (q16 > GS89_MAX_FACTOR_Q16) q16 = GS89_MAX_FACTOR_Q16;
    whole = q16 / GS89_Q16_ONE;
    frac = q16 % GS89_Q16_ONE;
    if (whole > 0 && value > GS89_MAX_DIM / whole) a = GS89_MAX_DIM;
    else a = value * whole;
    if (value > 32767) value = 32767;
    b = (value * frac + 32768) / GS89_Q16_ONE;
    if (a > GS89_MAX_DIM - b) return GS89_MAX_DIM;
    return a + b;
}

static gs89_s32 gs89_mul_percent(gs89_s32 value, gs89_s32 percent)
{
    gs89_s32 whole;
    gs89_s32 rem;
    gs89_s32 a;
    gs89_s32 b;
    if (value <= 0 || percent <= 0) return 0;
    if (percent > 1600) percent = 1600;
    whole = percent / 100;
    rem = percent % 100;
    if (whole > 0 && value > GS89_MAX_DIM / whole) a = GS89_MAX_DIM;
    else a = value * whole;
    if (value > GS89_MAX_DIM) value = GS89_MAX_DIM;
    b = (value * rem + 50) / 100;
    if (a > GS89_MAX_DIM - b) return GS89_MAX_DIM;
    return a + b;
}

void gs89_identity(GS89_Spec *spec)
{
    if (!spec) return;
    spec->mode = GS89_MODE_IDENTITY;
    spec->scale_x_q16 = GS89_Q16_ONE;
    spec->scale_y_q16 = GS89_Q16_ONE;
    spec->percent_x = 100;
    spec->percent_y = 100;
    spec->target_w = 0;
    spec->target_h = 0;
}

int gs89_set_factor_q16(GS89_Spec *spec, gs89_s32 x_q16, gs89_s32 y_q16)
{
    if (!spec || x_q16 <= 0 || y_q16 <= 0 || x_q16 > GS89_MAX_FACTOR_Q16 || y_q16 > GS89_MAX_FACTOR_Q16) return 0;
    gs89_identity(spec);
    spec->mode = GS89_MODE_FACTOR;
    spec->scale_x_q16 = x_q16;
    spec->scale_y_q16 = y_q16;
    return 1;
}

int gs89_set_factor_ratio(GS89_Spec *spec, gs89_s32 x_num, gs89_s32 x_den,
                          gs89_s32 y_num, gs89_s32 y_den)
{
    gs89_s32 xq;
    gs89_s32 yq;
    if (!spec || x_num <= 0 || x_den <= 0 || y_num <= 0 || y_den <= 0) return 0;
    if (x_num > 16 * x_den || y_num > 16 * y_den) return 0;
    xq = (x_num / x_den) * GS89_Q16_ONE + ((x_num % x_den) * GS89_Q16_ONE) / x_den;
    yq = (y_num / y_den) * GS89_Q16_ONE + ((y_num % y_den) * GS89_Q16_ONE) / y_den;
    return gs89_set_factor_q16(spec, xq, yq);
}

int gs89_set_percent(GS89_Spec *spec, gs89_s32 percent_x, gs89_s32 percent_y)
{
    if (!spec || percent_x <= 0 || percent_y <= 0 || percent_x > 1600 || percent_y > 1600) return 0;
    gs89_identity(spec);
    spec->mode = GS89_MODE_PERCENT;
    spec->percent_x = percent_x;
    spec->percent_y = percent_y;
    return 1;
}

int gs89_set_target(GS89_Spec *spec, gs89_s32 width, gs89_s32 height)
{
    if (!spec || width <= 0 || height <= 0 || width > GS89_MAX_DIM || height > GS89_MAX_DIM) return 0;
    gs89_identity(spec);
    spec->mode = GS89_MODE_TARGET;
    spec->target_w = width;
    spec->target_h = height;
    return 1;
}

int gs89_resolve_size(const GS89_Spec *spec, gs89_s32 source_w, gs89_s32 source_h,
                      gs89_s32 *out_w, gs89_s32 *out_h)
{
    gs89_s32 w;
    gs89_s32 h;
    if (!spec || !out_w || !out_h || source_w <= 0 || source_h <= 0) return 0;
    w = source_w;
    h = source_h;
    if (spec->mode == GS89_MODE_FACTOR) {
        w = gs89_mul_q16(source_w, spec->scale_x_q16);
        h = gs89_mul_q16(source_h, spec->scale_y_q16);
    } else if (spec->mode == GS89_MODE_PERCENT) {
        w = gs89_mul_percent(source_w, spec->percent_x);
        h = gs89_mul_percent(source_h, spec->percent_y);
    } else if (spec->mode == GS89_MODE_TARGET) {
        w = spec->target_w;
        h = spec->target_h;
    }
    *out_w = gs89_clamp_dim(w);
    *out_h = gs89_clamp_dim(h);
    return 1;
}

gs89_s32 gs89_scale_x(const GS89_Spec *spec, gs89_s32 source_w, gs89_s32 source_h,
                       gs89_s32 value)
{
    gs89_s32 dw;
    gs89_s32 dh;
    (void)source_h;
    if (!spec || source_w <= 0) return value;
    if (!gs89_resolve_size(spec, source_w, source_h > 0 ? source_h : 1, &dw, &dh)) return value;
    if (value == 0) return 0;
    if (value > 0) return (value * dw + source_w / 2) / source_w;
    return -(((-value) * dw + source_w / 2) / source_w);
}

gs89_s32 gs89_scale_y(const GS89_Spec *spec, gs89_s32 source_w, gs89_s32 source_h,
                       gs89_s32 value)
{
    gs89_s32 dw;
    gs89_s32 dh;
    (void)source_w;
    if (!spec || source_h <= 0) return value;
    if (!gs89_resolve_size(spec, source_w > 0 ? source_w : 1, source_h, &dw, &dh)) return value;
    if (value == 0) return 0;
    if (value > 0) return (value * dh + source_h / 2) / source_h;
    return -(((-value) * dh + source_h / 2) / source_h);
}
