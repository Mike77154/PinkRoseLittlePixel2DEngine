#include "atln/atln_warper.h"

#define ATLN_WARP_PI ((ATLN_Fixed)205887L)
#define ATLN_WARP_TWO_PI ((ATLN_Fixed)411775L)
#define ATLN_WARP_HALF_PI ((ATLN_Fixed)102943L)
#define ATLN_WARP_LN2 ((ATLN_Fixed)45426L)

static ATLN_Fixed atln_clamp01(ATLN_Fixed t)
{
    if (t < 0) return 0;
    if (t > ATLN_FIXED_ONE) return ATLN_FIXED_ONE;
    return t;
}

static ATLN_Fixed atln_warp_wrap_pi(ATLN_Fixed r)
{
    while (r > ATLN_WARP_PI) r = r - ATLN_WARP_TWO_PI;
    while (r < -ATLN_WARP_PI) r = r + ATLN_WARP_TWO_PI;
    return r;
}

static ATLN_Fixed atln_warp_sin_rad(ATLN_Fixed r)
{
    ATLN_Fixed x;
    ATLN_Fixed x2;
    ATLN_Fixed x3;
    ATLN_Fixed x5;
    x = atln_warp_wrap_pi(r);
    x2 = atln_fixed_mul(x, x);
    x3 = atln_fixed_mul(x2, x);
    x5 = atln_fixed_mul(x3, x2);
    return x - atln_fixed_div(x3, atln_fixed_from_int(6)) + atln_fixed_div(x5, atln_fixed_from_int(120));
}

static ATLN_Fixed atln_warp_cos_rad(ATLN_Fixed r)
{
    return atln_warp_sin_rad(r + ATLN_WARP_HALF_PI);
}

static ATLN_Fixed atln_warp_sqrt(ATLN_Fixed x)
{
    ATLN_Fixed g;
    int i;
    if (x <= 0) return 0;
    g = x;
    if (g < ATLN_FIXED_ONE) g = ATLN_FIXED_ONE;
    i = 0;
    while (i < 12) {
        g = (g + atln_fixed_div(x, g)) >> 1;
        i = i + 1;
    }
    return g;
}

static ATLN_Fixed atln_warp_pow2(ATLN_Fixed e)
{
    int whole;
    ATLN_Fixed frac;
    ATLN_Fixed f2;
    ATLN_Fixed f3;
    ATLN_Fixed y;
    whole = (int) (e >> ATLN_FIXED_SHIFT);
    frac = e - ((ATLN_Fixed) whole << ATLN_FIXED_SHIFT);
    if (frac < 0) {
        whole = whole - 1;
        frac = frac + ATLN_FIXED_ONE;
    }
    f2 = atln_fixed_mul(frac, frac);
    f3 = atln_fixed_mul(f2, frac);
    y = ATLN_FIXED_ONE + atln_fixed_mul(ATLN_WARP_LN2, frac);
    y = y + atln_fixed_mul(atln_fixed_div(atln_fixed_mul(ATLN_WARP_LN2, ATLN_WARP_LN2), atln_fixed_from_int(2)), f2);
    y = y + atln_fixed_mul(atln_fixed_div(atln_fixed_mul(atln_fixed_mul(ATLN_WARP_LN2, ATLN_WARP_LN2), ATLN_WARP_LN2), atln_fixed_from_int(6)), f3);
    if (whole >= 0) {
        while (whole > 0 && y < (ATLN_Fixed) 1073741823L) {
            y = y << 1;
            whole = whole - 1;
        }
    } else {
        while (whole < 0) {
            y = y >> 1;
            whole = whole + 1;
        }
    }
    return y;
}

static ATLN_Fixed atln_warp_pow_int(ATLN_Fixed t, int p)
{
    ATLN_Fixed r;
    int i;
    r = ATLN_FIXED_ONE;
    i = 0;
    while (i < p) {
        r = atln_fixed_mul(r, t);
        i = i + 1;
    }
    return r;
}

static ATLN_Fixed atln_in_quad(ATLN_Fixed t) { t = atln_clamp01(t); return atln_fixed_mul(t, t); }
static ATLN_Fixed atln_out_quad(ATLN_Fixed t) { ATLN_Fixed u; t = atln_clamp01(t); u = ATLN_FIXED_ONE - t; return ATLN_FIXED_ONE - atln_fixed_mul(u, u); }
static ATLN_Fixed atln_inout_quad(ATLN_Fixed t)
{
    t = atln_clamp01(t);
    if (t < ATLN_FIXED_HALF) return atln_fixed_mul(atln_fixed_from_int(2), atln_fixed_mul(t, t));
    return ATLN_FIXED_ONE - atln_fixed_div(atln_warp_pow_int(atln_fixed_from_int(2) - atln_fixed_mul(atln_fixed_from_int(2), t), 2), atln_fixed_from_int(2));
}

static ATLN_Fixed atln_in_cubic(ATLN_Fixed t) { t = atln_clamp01(t); return atln_warp_pow_int(t, 3); }
static ATLN_Fixed atln_out_cubic(ATLN_Fixed t) { ATLN_Fixed u; t = atln_clamp01(t); u = ATLN_FIXED_ONE - t; return ATLN_FIXED_ONE - atln_warp_pow_int(u, 3); }
static ATLN_Fixed atln_inout_cubic(ATLN_Fixed t)
{
    t = atln_clamp01(t);
    if (t < ATLN_FIXED_HALF) return atln_fixed_mul(atln_fixed_from_int(4), atln_warp_pow_int(t, 3));
    return ATLN_FIXED_ONE - atln_fixed_div(atln_warp_pow_int(atln_fixed_from_int(2) - atln_fixed_mul(atln_fixed_from_int(2), t), 3), atln_fixed_from_int(2));
}

static ATLN_Fixed atln_in_quart(ATLN_Fixed t) { t = atln_clamp01(t); return atln_warp_pow_int(t, 4); }
static ATLN_Fixed atln_out_quart(ATLN_Fixed t) { ATLN_Fixed u; t = atln_clamp01(t); u = ATLN_FIXED_ONE - t; return ATLN_FIXED_ONE - atln_warp_pow_int(u, 4); }
static ATLN_Fixed atln_inout_quart(ATLN_Fixed t)
{
    t = atln_clamp01(t);
    if (t < ATLN_FIXED_HALF) return atln_fixed_mul(atln_fixed_from_int(8), atln_warp_pow_int(t, 4));
    return ATLN_FIXED_ONE - atln_fixed_div(atln_warp_pow_int(atln_fixed_from_int(2) - atln_fixed_mul(atln_fixed_from_int(2), t), 4), atln_fixed_from_int(2));
}

static ATLN_Fixed atln_in_quint(ATLN_Fixed t) { t = atln_clamp01(t); return atln_warp_pow_int(t, 5); }
static ATLN_Fixed atln_out_quint(ATLN_Fixed t) { ATLN_Fixed u; t = atln_clamp01(t); u = ATLN_FIXED_ONE - t; return ATLN_FIXED_ONE - atln_warp_pow_int(u, 5); }
static ATLN_Fixed atln_inout_quint(ATLN_Fixed t)
{
    t = atln_clamp01(t);
    if (t < ATLN_FIXED_HALF) return atln_fixed_mul(atln_fixed_from_int(16), atln_warp_pow_int(t, 5));
    return ATLN_FIXED_ONE - atln_fixed_div(atln_warp_pow_int(atln_fixed_from_int(2) - atln_fixed_mul(atln_fixed_from_int(2), t), 5), atln_fixed_from_int(2));
}

static ATLN_Fixed atln_in_circ(ATLN_Fixed t)
{
    ATLN_Fixed u;
    t = atln_clamp01(t);
    u = ATLN_FIXED_ONE - atln_fixed_mul(t, t);
    return ATLN_FIXED_ONE - atln_warp_sqrt(u);
}

static ATLN_Fixed atln_out_circ(ATLN_Fixed t)
{
    ATLN_Fixed u;
    t = atln_clamp01(t) - ATLN_FIXED_ONE;
    u = ATLN_FIXED_ONE - atln_fixed_mul(t, t);
    return atln_warp_sqrt(u);
}

static ATLN_Fixed atln_inout_circ(ATLN_Fixed t)
{
    ATLN_Fixed x;
    t = atln_clamp01(t);
    if (t < ATLN_FIXED_HALF) {
        x = atln_fixed_mul(atln_fixed_from_int(2), t);
        return atln_fixed_div(ATLN_FIXED_ONE - atln_warp_sqrt(ATLN_FIXED_ONE - atln_fixed_mul(x, x)), atln_fixed_from_int(2));
    }
    x = atln_fixed_from_int(2) - atln_fixed_mul(atln_fixed_from_int(2), t);
    return atln_fixed_div(atln_warp_sqrt(ATLN_FIXED_ONE - atln_fixed_mul(x, x)) + ATLN_FIXED_ONE, atln_fixed_from_int(2));
}

static ATLN_Fixed atln_out_bounce(ATLN_Fixed t)
{
    ATLN_Fixed n1;
    ATLN_Fixed d1;
    ATLN_Fixed x;
    t = atln_clamp01(t);
    n1 = (ATLN_Fixed) 495616L;
    d1 = (ATLN_Fixed) 180224L;
    if (t < atln_fixed_div(ATLN_FIXED_ONE, d1)) {
        return atln_fixed_mul(n1, atln_fixed_mul(t, t));
    }
    if (t < atln_fixed_div(atln_fixed_from_int(2), d1)) {
        x = t - atln_fixed_div((ATLN_Fixed) 98304L, d1);
        return atln_fixed_mul(n1, atln_fixed_mul(x, x)) + (ATLN_Fixed) 49152L;
    }
    if (t < atln_fixed_div((ATLN_Fixed) 163840L, d1)) {
        x = t - atln_fixed_div((ATLN_Fixed) 147456L, d1);
        return atln_fixed_mul(n1, atln_fixed_mul(x, x)) + (ATLN_Fixed) 61440L;
    }
    x = t - atln_fixed_div((ATLN_Fixed) 172032L, d1);
    return atln_fixed_mul(n1, atln_fixed_mul(x, x)) + (ATLN_Fixed) 64512L;
}

static ATLN_Fixed atln_in_bounce(ATLN_Fixed t)
{
    return ATLN_FIXED_ONE - atln_out_bounce(ATLN_FIXED_ONE - atln_clamp01(t));
}

static ATLN_Fixed atln_inout_bounce(ATLN_Fixed t)
{
    t = atln_clamp01(t);
    if (t < ATLN_FIXED_HALF) {
        return atln_fixed_div(ATLN_FIXED_ONE - atln_out_bounce(ATLN_FIXED_ONE - (t << 1)), atln_fixed_from_int(2));
    }
    return atln_fixed_div(ATLN_FIXED_ONE + atln_out_bounce((t << 1) - ATLN_FIXED_ONE), atln_fixed_from_int(2));
}

static ATLN_Fixed atln_in_back(ATLN_Fixed t)
{
    ATLN_Fixed c1;
    ATLN_Fixed c3;
    t = atln_clamp01(t);
    c1 = (ATLN_Fixed) 111515L;
    c3 = (ATLN_Fixed) 177051L;
    return atln_fixed_mul(c3, atln_warp_pow_int(t, 3)) - atln_fixed_mul(c1, atln_warp_pow_int(t, 2));
}

static ATLN_Fixed atln_out_back(ATLN_Fixed t)
{
    ATLN_Fixed c1;
    ATLN_Fixed c3;
    ATLN_Fixed x;
    t = atln_clamp01(t);
    c1 = (ATLN_Fixed) 111515L;
    c3 = (ATLN_Fixed) 177051L;
    x = t - ATLN_FIXED_ONE;
    return ATLN_FIXED_ONE + atln_fixed_mul(c3, atln_warp_pow_int(x, 3)) + atln_fixed_mul(c1, atln_warp_pow_int(x, 2));
}

static ATLN_Fixed atln_inout_back(ATLN_Fixed t)
{
    ATLN_Fixed c2;
    ATLN_Fixed x;
    t = atln_clamp01(t);
    c2 = (ATLN_Fixed) 111515L;
    c2 = atln_fixed_mul(c2, (ATLN_Fixed) 96993L);
    if (t < ATLN_FIXED_HALF) {
        x = t << 1;
        return atln_fixed_div(atln_fixed_mul(atln_warp_pow_int(x, 2), atln_fixed_mul(c2 + ATLN_FIXED_ONE, x) - c2), atln_fixed_from_int(2));
    }
    x = (t << 1) - atln_fixed_from_int(2);
    return atln_fixed_div(atln_fixed_mul(atln_warp_pow_int(x, 2), atln_fixed_mul(c2 + ATLN_FIXED_ONE, x) + c2) + atln_fixed_from_int(2), atln_fixed_from_int(2));
}

static ATLN_Fixed atln_in_expo(ATLN_Fixed t)
{
    t = atln_clamp01(t);
    if (t == 0) return 0;
    return atln_warp_pow2(atln_fixed_mul(atln_fixed_from_int(10), t) - atln_fixed_from_int(10));
}

static ATLN_Fixed atln_out_expo(ATLN_Fixed t)
{
    t = atln_clamp01(t);
    if (t == ATLN_FIXED_ONE) return ATLN_FIXED_ONE;
    return ATLN_FIXED_ONE - atln_warp_pow2(-atln_fixed_mul(atln_fixed_from_int(10), t));
}

static ATLN_Fixed atln_inout_expo(ATLN_Fixed t)
{
    t = atln_clamp01(t);
    if (t == 0) return 0;
    if (t == ATLN_FIXED_ONE) return ATLN_FIXED_ONE;
    if (t < ATLN_FIXED_HALF) return atln_fixed_div(atln_warp_pow2(atln_fixed_mul(atln_fixed_from_int(20), t) - atln_fixed_from_int(10)), atln_fixed_from_int(2));
    return atln_fixed_div(atln_fixed_from_int(2) - atln_warp_pow2(atln_fixed_from_int(10) - atln_fixed_mul(atln_fixed_from_int(20), t)), atln_fixed_from_int(2));
}

static ATLN_Fixed atln_out_elastic(ATLN_Fixed t)
{
    ATLN_Fixed c4;
    ATLN_Fixed a;
    ATLN_Fixed s;
    t = atln_clamp01(t);
    if (t == 0) return 0;
    if (t == ATLN_FIXED_ONE) return ATLN_FIXED_ONE;
    c4 = (ATLN_Fixed) 274517L;
    a = atln_fixed_mul(atln_fixed_from_int(10), t) - (ATLN_Fixed) 49152L;
    s = atln_warp_sin_rad(atln_fixed_mul(a, c4));
    return atln_fixed_mul(atln_warp_pow2(-atln_fixed_mul(atln_fixed_from_int(10), t)), s) + ATLN_FIXED_ONE;
}

static ATLN_Fixed atln_in_elastic(ATLN_Fixed t)
{
    ATLN_Fixed c4;
    ATLN_Fixed a;
    ATLN_Fixed s;
    t = atln_clamp01(t);
    if (t == 0) return 0;
    if (t == ATLN_FIXED_ONE) return ATLN_FIXED_ONE;
    c4 = (ATLN_Fixed) 274517L;
    a = atln_fixed_mul(atln_fixed_from_int(10), t) - (ATLN_Fixed) 704512L;
    s = atln_warp_sin_rad(atln_fixed_mul(a, c4));
    return -atln_fixed_mul(atln_warp_pow2(atln_fixed_mul(atln_fixed_from_int(10), t) - atln_fixed_from_int(10)), s);
}

static ATLN_Fixed atln_inout_elastic(ATLN_Fixed t)
{
    ATLN_Fixed c5;
    ATLN_Fixed a;
    ATLN_Fixed s;
    t = atln_clamp01(t);
    if (t == 0) return 0;
    if (t == ATLN_FIXED_ONE) return ATLN_FIXED_ONE;
    c5 = (ATLN_Fixed) 91437L;
    if (t < ATLN_FIXED_HALF) {
        a = atln_fixed_mul(atln_fixed_from_int(20), t) - (ATLN_Fixed) 729088L;
        s = atln_warp_sin_rad(atln_fixed_mul(a, c5));
        return -atln_fixed_div(atln_fixed_mul(atln_warp_pow2(atln_fixed_mul(atln_fixed_from_int(20), t) - atln_fixed_from_int(10)), s), atln_fixed_from_int(2));
    }
    a = atln_fixed_mul(atln_fixed_from_int(20), t) - (ATLN_Fixed) 729088L;
    s = atln_warp_sin_rad(atln_fixed_mul(a, c5));
    return atln_fixed_div(atln_fixed_mul(atln_warp_pow2(atln_fixed_from_int(10) - atln_fixed_mul(atln_fixed_from_int(20), t)), s), atln_fixed_from_int(2)) + ATLN_FIXED_ONE;
}

ATLN_Fixed atln_warper_pause(ATLN_Fixed t)
{
    if (t >= ATLN_FIXED_ONE) return ATLN_FIXED_ONE;
    return 0;
}

ATLN_Fixed atln_warper_instant(ATLN_Fixed t)
{
    (void) t;
    return ATLN_FIXED_ONE;
}

ATLN_Fixed atln_warper_linear(ATLN_Fixed t) { return atln_clamp01(t); }
ATLN_Fixed atln_warper_ease(ATLN_Fixed t) { t = atln_clamp01(t); return ATLN_FIXED_HALF - atln_fixed_div(atln_warp_cos_rad(atln_fixed_mul(ATLN_WARP_PI, t)), atln_fixed_from_int(2)); }
ATLN_Fixed atln_warper_easein(ATLN_Fixed t) { t = atln_clamp01(t); return atln_warp_cos_rad(atln_fixed_mul(ATLN_FIXED_ONE - t, ATLN_WARP_HALF_PI)); }
ATLN_Fixed atln_warper_easeout(ATLN_Fixed t) { t = atln_clamp01(t); return ATLN_FIXED_ONE - atln_warp_cos_rad(atln_fixed_mul(t, ATLN_WARP_HALF_PI)); }
ATLN_Fixed atln_warper_ease_back(ATLN_Fixed t) { return atln_inout_back(t); }
ATLN_Fixed atln_warper_ease_bounce(ATLN_Fixed t) { return atln_inout_bounce(t); }
ATLN_Fixed atln_warper_ease_circ(ATLN_Fixed t) { return atln_inout_circ(t); }
ATLN_Fixed atln_warper_ease_cubic(ATLN_Fixed t) { return atln_inout_cubic(t); }
ATLN_Fixed atln_warper_ease_elastic(ATLN_Fixed t) { return atln_inout_elastic(t); }
ATLN_Fixed atln_warper_ease_expo(ATLN_Fixed t) { return atln_inout_expo(t); }
ATLN_Fixed atln_warper_ease_quad(ATLN_Fixed t) { return atln_inout_quad(t); }
ATLN_Fixed atln_warper_ease_quart(ATLN_Fixed t) { return atln_inout_quart(t); }
ATLN_Fixed atln_warper_ease_quint(ATLN_Fixed t) { return atln_inout_quint(t); }
ATLN_Fixed atln_warper_easein_back(ATLN_Fixed t) { return atln_out_back(t); }
ATLN_Fixed atln_warper_easein_bounce(ATLN_Fixed t) { return atln_out_bounce(t); }
ATLN_Fixed atln_warper_easein_circ(ATLN_Fixed t) { return atln_out_circ(t); }
ATLN_Fixed atln_warper_easein_cubic(ATLN_Fixed t) { return atln_out_cubic(t); }
ATLN_Fixed atln_warper_easein_elastic(ATLN_Fixed t) { return atln_out_elastic(t); }
ATLN_Fixed atln_warper_easein_expo(ATLN_Fixed t) { return atln_out_expo(t); }
ATLN_Fixed atln_warper_easein_quad(ATLN_Fixed t) { return atln_out_quad(t); }
ATLN_Fixed atln_warper_easein_quart(ATLN_Fixed t) { return atln_out_quart(t); }
ATLN_Fixed atln_warper_easein_quint(ATLN_Fixed t) { return atln_out_quint(t); }
ATLN_Fixed atln_warper_easeout_back(ATLN_Fixed t) { return atln_in_back(t); }
ATLN_Fixed atln_warper_easeout_bounce(ATLN_Fixed t) { return atln_in_bounce(t); }
ATLN_Fixed atln_warper_easeout_circ(ATLN_Fixed t) { return atln_in_circ(t); }
ATLN_Fixed atln_warper_easeout_cubic(ATLN_Fixed t) { return atln_in_cubic(t); }
ATLN_Fixed atln_warper_easeout_elastic(ATLN_Fixed t) { return atln_in_elastic(t); }
ATLN_Fixed atln_warper_easeout_expo(ATLN_Fixed t) { return atln_in_expo(t); }
ATLN_Fixed atln_warper_easeout_quad(ATLN_Fixed t) { return atln_in_quad(t); }
ATLN_Fixed atln_warper_easeout_quart(ATLN_Fixed t) { return atln_in_quart(t); }
ATLN_Fixed atln_warper_easeout_quint(ATLN_Fixed t) { return atln_in_quint(t); }

ATLN_WarperFn atln_warper_find_builtin(ATLN_Span name)
{
    if (atln_span_eq_cstr(name, "pause")) return atln_warper_pause;
    if (atln_span_eq_cstr(name, "instant")) return atln_warper_instant;
    if (atln_span_eq_cstr(name, "linear")) return atln_warper_linear;
    if (atln_span_eq_cstr(name, "ease")) return atln_warper_ease;
    if (atln_span_eq_cstr(name, "easein")) return atln_warper_easein;
    if (atln_span_eq_cstr(name, "easeout")) return atln_warper_easeout;
    if (atln_span_eq_cstr(name, "ease_back")) return atln_warper_ease_back;
    if (atln_span_eq_cstr(name, "ease_bounce")) return atln_warper_ease_bounce;
    if (atln_span_eq_cstr(name, "ease_circ")) return atln_warper_ease_circ;
    if (atln_span_eq_cstr(name, "ease_cubic")) return atln_warper_ease_cubic;
    if (atln_span_eq_cstr(name, "ease_elastic")) return atln_warper_ease_elastic;
    if (atln_span_eq_cstr(name, "ease_expo")) return atln_warper_ease_expo;
    if (atln_span_eq_cstr(name, "ease_quad")) return atln_warper_ease_quad;
    if (atln_span_eq_cstr(name, "ease_quart")) return atln_warper_ease_quart;
    if (atln_span_eq_cstr(name, "ease_quint")) return atln_warper_ease_quint;
    if (atln_span_eq_cstr(name, "easein_back")) return atln_warper_easein_back;
    if (atln_span_eq_cstr(name, "easein_bounce")) return atln_warper_easein_bounce;
    if (atln_span_eq_cstr(name, "easein_circ")) return atln_warper_easein_circ;
    if (atln_span_eq_cstr(name, "easein_cubic")) return atln_warper_easein_cubic;
    if (atln_span_eq_cstr(name, "easein_elastic")) return atln_warper_easein_elastic;
    if (atln_span_eq_cstr(name, "easein_expo")) return atln_warper_easein_expo;
    if (atln_span_eq_cstr(name, "easein_quad")) return atln_warper_easein_quad;
    if (atln_span_eq_cstr(name, "easein_quart")) return atln_warper_easein_quart;
    if (atln_span_eq_cstr(name, "easein_quint")) return atln_warper_easein_quint;
    if (atln_span_eq_cstr(name, "easeout_back")) return atln_warper_easeout_back;
    if (atln_span_eq_cstr(name, "easeout_bounce")) return atln_warper_easeout_bounce;
    if (atln_span_eq_cstr(name, "easeout_circ")) return atln_warper_easeout_circ;
    if (atln_span_eq_cstr(name, "easeout_cubic")) return atln_warper_easeout_cubic;
    if (atln_span_eq_cstr(name, "easeout_elastic")) return atln_warper_easeout_elastic;
    if (atln_span_eq_cstr(name, "easeout_expo")) return atln_warper_easeout_expo;
    if (atln_span_eq_cstr(name, "easeout_quad")) return atln_warper_easeout_quad;
    if (atln_span_eq_cstr(name, "easeout_quart")) return atln_warper_easeout_quart;
    if (atln_span_eq_cstr(name, "easeout_quint")) return atln_warper_easeout_quint;
    return 0;
}

ATLN_Fixed atln_warper_apply_builtin(ATLN_Span name, ATLN_Fixed t)
{
    ATLN_WarperFn fn;
    fn = atln_warper_find_builtin(name);
    if (fn == 0) {
        return atln_clamp01(t);
    }
    return fn(t);
}
