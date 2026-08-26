#include <stdio.h>
#include "nakama_camera_dsl/nakama_camera_dsl.h"

nkd_fx nkd_fx_from_int(long v)
{
    return v * NKD_FX_SCALE;
}

nkd_fx nkd_fx_from_parts(int sign, long whole, long frac, int frac_digits)
{
    nkd_fx v;
    while (frac_digits < 3) {
        frac *= 10L;
        frac_digits += 1;
    }
    while (frac_digits > 3) {
        frac /= 10L;
        frac_digits -= 1;
    }
    v = whole * NKD_FX_SCALE + frac;
    if (sign < 0) {
        v = -v;
    }
    return v;
}

nkd_fx nkd_fx_ratio(nkd_fx numerator, nkd_fx denominator)
{
    if (denominator == 0) {
        return 0;
    }
    return (numerator * NKD_FX_SCALE) / denominator;
}

long nkd_fx_to_int(nkd_fx v)
{
    return v / NKD_FX_SCALE;
}

nkd_fx nkd_fx_add(nkd_fx a, nkd_fx b)
{
    return a + b;
}

nkd_fx nkd_fx_sub(nkd_fx a, nkd_fx b)
{
    return a - b;
}

nkd_fx nkd_fx_mul(nkd_fx a, nkd_fx b)
{
    return (a * b) / NKD_FX_SCALE;
}

nkd_fx nkd_fx_div(nkd_fx a, nkd_fx b)
{
    if (b == 0) {
        return 0;
    }
    return (a * NKD_FX_SCALE) / b;
}

void nkd_fx_to_text(nkd_fx v, char *out_text, int out_cap)
{
    long av;
    long whole;
    long frac;
    char tmp[48];
    if (out_text == 0 || out_cap <= 0) {
        return;
    }
    if (v < 0) {
        av = -v;
    } else {
        av = v;
    }
    whole = av / NKD_FX_SCALE;
    frac = av % NKD_FX_SCALE;
    if (v < 0) {
        sprintf(tmp, "-%ld.%03ld", whole, frac);
    } else {
        sprintf(tmp, "%ld.%03ld", whole, frac);
    }
    nkd_text_copy(out_text, out_cap, tmp);
}

nkd_vec3 nkd_vec3_make(nkd_fx x, nkd_fx y, nkd_fx z)
{
    nkd_vec3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    return v;
}

nkd_vec3 nkd_vec3_zero(void)
{
    return nkd_vec3_make(0, 0, 0);
}

nkd_vec3 nkd_vec3_add(nkd_vec3 a, nkd_vec3 b)
{
    nkd_vec3 v;
    v.x = a.x + b.x;
    v.y = a.y + b.y;
    v.z = a.z + b.z;
    return v;
}
