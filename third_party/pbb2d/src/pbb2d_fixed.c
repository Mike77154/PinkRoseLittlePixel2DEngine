#include "pbb2d_fixed.h"

static const int pbb2d_sin_q8[256] = {
       0,    6,   13,   19,   25,   31,   38,   44,   50,   56,   62,   68,   74,   80,   86,   92,
      98,  104,  109,  115,  121,  126,  132,  137,  142,  147,  152,  157,  162,  167,  172,  177,
     181,  185,  190,  194,  198,  202,  206,  209,  213,  216,  220,  223,  226,  229,  231,  234,
     237,  239,  241,  243,  245,  247,  248,  250,  251,  252,  253,  254,  255,  255,  256,  256,
     256,  256,  256,  255,  255,  254,  253,  252,  251,  250,  248,  247,  245,  243,  241,  239,
     237,  234,  231,  229,  226,  223,  220,  216,  213,  209,  206,  202,  198,  194,  190,  185,
     181,  177,  172,  167,  162,  157,  152,  147,  142,  137,  132,  126,  121,  115,  109,  104,
      98,   92,   86,   80,   74,   68,   62,   56,   50,   44,   38,   31,   25,   19,   13,    6,
       0,   -6,  -13,  -19,  -25,  -31,  -38,  -44,  -50,  -56,  -62,  -68,  -74,  -80,  -86,  -92,
     -98, -104, -109, -115, -121, -126, -132, -137, -142, -147, -152, -157, -162, -167, -172, -177,
    -181, -185, -190, -194, -198, -202, -206, -209, -213, -216, -220, -223, -226, -229, -231, -234,
    -237, -239, -241, -243, -245, -247, -248, -250, -251, -252, -253, -254, -255, -255, -256, -256,
    -256, -256, -256, -255, -255, -254, -253, -252, -251, -250, -248, -247, -245, -243, -241, -239,
    -237, -234, -231, -229, -226, -223, -220, -216, -213, -209, -206, -202, -198, -194, -190, -185,
    -181, -177, -172, -167, -162, -157, -152, -147, -142, -137, -132, -126, -121, -115, -109, -104,
     -98,  -92,  -86,  -80,  -74,  -68,  -62,  -56,  -50,  -44,  -38,  -31,  -25,  -19,  -13,   -6
};

static pbb2d_fp pbb2d_q8_to_fp(int v)
{
#if PBB2D_FP_SHIFT == 8
    return (pbb2d_fp)v;
#elif PBB2D_FP_SHIFT > 8
    return ((pbb2d_fp)v << (PBB2D_FP_SHIFT - 8));
#else
    return ((pbb2d_fp)v >> (8 - PBB2D_FP_SHIFT));
#endif
}

pbb2d_fp pbb2d_fp_mul(pbb2d_fp a, pbb2d_fp b)
{
    return (pbb2d_fp)(((PBB2D_FP_WIDE_TYPE)a * (PBB2D_FP_WIDE_TYPE)b) >> PBB2D_FP_SHIFT);
}

pbb2d_fp pbb2d_fp_div(pbb2d_fp a, pbb2d_fp b)
{
    if (b == 0) {
        return 0;
    }
    return (pbb2d_fp)(((PBB2D_FP_WIDE_TYPE)a << PBB2D_FP_SHIFT) / b);
}

pbb2d_fp pbb2d_fp_abs(pbb2d_fp v)
{
    if (v < 0) {
        return -v;
    }
    return v;
}

pbb2d_fp pbb2d_fp_min(pbb2d_fp a, pbb2d_fp b)
{
    if (a < b) {
        return a;
    }
    return b;
}

pbb2d_fp pbb2d_fp_max(pbb2d_fp a, pbb2d_fp b)
{
    if (a > b) {
        return a;
    }
    return b;
}

pbb2d_fp pbb2d_fp_clamp(pbb2d_fp v, pbb2d_fp lo, pbb2d_fp hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

int pbb2d_fp_sign(pbb2d_fp v)
{
    if (v < 0) {
        return -1;
    }
    if (v > 0) {
        return 1;
    }
    return 0;
}

pbb2d_fp pbb2d_vec_len_approx(pbb2d_fp x, pbb2d_fp y)
{
    pbb2d_fp ax;
    pbb2d_fp ay;
    pbb2d_fp hi;
    pbb2d_fp lo;

    ax = pbb2d_fp_abs(x);
    ay = pbb2d_fp_abs(y);
    if (ax > ay) {
        hi = ax;
        lo = ay;
    } else {
        hi = ay;
        lo = ax;
    }
    return hi + (lo >> 1);
}

void pbb2d_vec_set_len_approx(pbb2d_fp x, pbb2d_fp y, pbb2d_fp len, pbb2d_fp *out_x, pbb2d_fp *out_y)
{
    pbb2d_fp current;
    pbb2d_fp scale;

    current = pbb2d_vec_len_approx(x, y);
    if (current <= 0) {
        *out_x = 0;
        *out_y = 0;
        return;
    }
    scale = pbb2d_fp_div(len, current);
    *out_x = pbb2d_fp_mul(x, scale);
    *out_y = pbb2d_fp_mul(y, scale);
}

void pbb2d_vec_limit_approx(pbb2d_fp *x, pbb2d_fp *y, pbb2d_fp max_len)
{
    pbb2d_fp current;

    if (max_len <= 0) {
        return;
    }
    current = pbb2d_vec_len_approx(*x, *y);
    if (current > max_len) {
        pbb2d_vec_set_len_approx(*x, *y, max_len, x, y);
    }
}

pbb2d_fp pbb2d_sin_u8(int phase)
{
    return pbb2d_q8_to_fp(pbb2d_sin_q8[phase & 255]);
}

pbb2d_fp pbb2d_cos_u8(int phase)
{
    return pbb2d_sin_u8((phase + 64) & 255);
}

pbb2d_fp pbb2d_triangle_u8(int phase)
{
    int p;
    int v;

    p = phase & 255;
    if (p < 64) {
        v = p * 4;
    } else if (p < 192) {
        v = 512 - (p * 4);
    } else {
        v = (p * 4) - 1024;
    }
    return pbb2d_q8_to_fp(v);
}

void pbb2d_vec_from_angle_u8(int phase, pbb2d_fp len, pbb2d_fp *out_x, pbb2d_fp *out_y)
{
    pbb2d_fp cx;
    pbb2d_fp sy;

    cx = pbb2d_cos_u8(phase);
    sy = pbb2d_sin_u8(phase);
    *out_x = pbb2d_fp_mul(cx, len);
    *out_y = pbb2d_fp_mul(sy, len);
}

pbb2d_fp pbb2d_fp_dot(pbb2d_fp ax, pbb2d_fp ay, pbb2d_fp bx, pbb2d_fp by)
{
    return pbb2d_fp_mul(ax, bx) + pbb2d_fp_mul(ay, by);
}

void pbb2d_vec_reflect(pbb2d_fp vx, pbb2d_fp vy, pbb2d_fp normal_x, pbb2d_fp normal_y, pbb2d_fp *out_x, pbb2d_fp *out_y)
{
    pbb2d_fp nx;
    pbb2d_fp ny;
    pbb2d_fp dot;
    pbb2d_fp twice_dot;

    if (out_x == 0 || out_y == 0) {
        return;
    }
    if (normal_x == 0 && normal_y == 0) {
        *out_x = -vx;
        *out_y = -vy;
        return;
    }
    pbb2d_vec_set_len_approx(normal_x, normal_y, PBB2D_FP_ONE, &nx, &ny);
    dot = pbb2d_fp_dot(vx, vy, nx, ny);
    twice_dot = dot + dot;
    *out_x = vx - pbb2d_fp_mul(twice_dot, nx);
    *out_y = vy - pbb2d_fp_mul(twice_dot, ny);
}

int pbb2d_vec_phase_approx(pbb2d_fp x, pbb2d_fp y)
{
    int i;
    int best;
    pbb2d_fp best_dot;
    pbb2d_fp cx;
    pbb2d_fp sy;
    pbb2d_fp dot;

    if (x == 0 && y == 0) {
        return 0;
    }
    best = 0;
    best_dot = (pbb2d_fp)-2147483647L;
    for (i = 0; i < 256; ++i) {
        cx = pbb2d_cos_u8(i);
        sy = pbb2d_sin_u8(i);
        dot = pbb2d_fp_dot(x, y, cx, sy);
        if (i == 0 || dot > best_dot) {
            best_dot = dot;
            best = i;
        }
    }
    return best & 255;
}

unsigned int pbb2d_rng_next(unsigned int *state)
{
    unsigned int s;

    if (state == 0) {
        return 0u;
    }
    s = *state;
    if (s == 0u) {
        s = PBB2D_RNG_DEFAULT_SEED;
    }
    s = (s * 1103515245u) + 12345u;
    *state = s;
    return s;
}

int pbb2d_rng_range(unsigned int *state, int min_value, int max_value)
{
    unsigned int r;
    unsigned int span;

    if (max_value <= min_value) {
        return min_value;
    }
    r = pbb2d_rng_next(state);
    span = (unsigned int)(max_value - min_value + 1);
    return min_value + (int)((r >> 16) % span);
}
