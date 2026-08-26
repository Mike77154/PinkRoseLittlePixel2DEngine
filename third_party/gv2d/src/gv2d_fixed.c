#include "gv2d/gv2d_fixed.h"

gv2d_fx gv2d_fx_from_int(long n)
{
    return (gv2d_fx)(n * (long)GV2D_FX_ONE);
}

long gv2d_fx_to_int(gv2d_fx x)
{
    return (long)(x / GV2D_FX_ONE);
}

long gv2d_fx_floor_to_int(gv2d_fx x)
{
    long q;
    gv2d_fx r;

    q = (long)(x / GV2D_FX_ONE);
    r = (gv2d_fx)(x % GV2D_FX_ONE);
    if (x < 0 && r != 0) {
        q -= 1;
    }
    return q;
}

gv2d_fx gv2d_fx_abs(gv2d_fx x)
{
    if (x < 0) {
        return (gv2d_fx)(-x);
    }
    return x;
}

gv2d_fx gv2d_fx_min(gv2d_fx a, gv2d_fx b)
{
    return a < b ? a : b;
}

gv2d_fx gv2d_fx_max(gv2d_fx a, gv2d_fx b)
{
    return a > b ? a : b;
}

gv2d_fx gv2d_fx_clamp(gv2d_fx x, gv2d_fx lo, gv2d_fx hi)
{
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

gv2d_fx gv2d_fx_mul(gv2d_fx a, gv2d_fx b)
{
    gv2d_wide w;

    w = (gv2d_wide)a * (gv2d_wide)b;
    return (gv2d_fx)(w / (gv2d_wide)GV2D_FX_ONE);
}

gv2d_fx gv2d_fx_div(gv2d_fx a, gv2d_fx b)
{
    gv2d_wide w;

    if (b == 0) {
        return 0;
    }
    w = (gv2d_wide)a * (gv2d_wide)GV2D_FX_ONE;
    return (gv2d_fx)(w / (gv2d_wide)b);
}

gv2d_wide gv2d_wide_abs(gv2d_wide x)
{
    if (x < 0) {
        return (gv2d_wide)(-x);
    }
    return x;
}

gv2d_wide gv2d_wide_mul_fx(gv2d_wide a, gv2d_fx b)
{
    gv2d_wide w;

    w = a * (gv2d_wide)b;
    return (gv2d_wide)(w / (gv2d_wide)GV2D_FX_ONE);
}

gv2d_vec2 gv2d_vec2_make(gv2d_fx x, gv2d_fx y)
{
    gv2d_vec2 v;

    v.x = x;
    v.y = y;
    return v;
}

gv2d_vec2 gv2d_vec2_sub(gv2d_vec2 a, gv2d_vec2 b)
{
    gv2d_vec2 v;

    v.x = (gv2d_fx)(a.x - b.x);
    v.y = (gv2d_fx)(a.y - b.y);
    return v;
}

gv2d_vec2 gv2d_vec2_add(gv2d_vec2 a, gv2d_vec2 b)
{
    gv2d_vec2 v;

    v.x = (gv2d_fx)(a.x + b.x);
    v.y = (gv2d_fx)(a.y + b.y);
    return v;
}

gv2d_vec2 gv2d_vec2_scale(gv2d_vec2 v, gv2d_fx s)
{
    gv2d_vec2 r;

    r.x = gv2d_fx_mul(v.x, s);
    r.y = gv2d_fx_mul(v.y, s);
    return r;
}

gv2d_wide gv2d_vec2_dot_wide(gv2d_vec2 a, gv2d_vec2 b)
{
    gv2d_wide x;
    gv2d_wide y;

    x = (gv2d_wide)a.x * (gv2d_wide)b.x;
    y = (gv2d_wide)a.y * (gv2d_wide)b.y;
    return (gv2d_wide)(x + y);
}

gv2d_wide gv2d_vec2_cross_wide(gv2d_vec2 a, gv2d_vec2 b)
{
    gv2d_wide x;
    gv2d_wide y;

    x = (gv2d_wide)a.x * (gv2d_wide)b.y;
    y = (gv2d_wide)a.y * (gv2d_wide)b.x;
    return (gv2d_wide)(x - y);
}

gv2d_wide gv2d_vec2_len2_wide(gv2d_vec2 v)
{
    gv2d_wide x;
    gv2d_wide y;

    x = (gv2d_wide)v.x * (gv2d_wide)v.x;
    y = (gv2d_wide)v.y * (gv2d_wide)v.y;
    return (gv2d_wide)(x + y);
}
