#include "../include/presentators/pr_fixed.h"

#include <limits.h>

static const pr_fixed g_pr_sin_table[256] = {
    0, 1608, 3216, 4821, 6424, 8022, 9616, 11204,
    12785, 14359, 15924, 17479, 19024, 20557, 22078, 23586,
    25080, 26558, 28020, 29466, 30893, 32303, 33692, 35062,
    36410, 37736, 39040, 40320, 41576, 42806, 44011, 45190,
    46341, 47464, 48559, 49624, 50660, 51665, 52639, 53581,
    54491, 55368, 56212, 57022, 57798, 58538, 59244, 59914,
    60547, 61145, 61705, 62228, 62714, 63162, 63572, 63944,
    64277, 64571, 64827, 65043, 65220, 65358, 65457, 65516,
    65536, 65516, 65457, 65358, 65220, 65043, 64827, 64571,
    64277, 63944, 63572, 63162, 62714, 62228, 61705, 61145,
    60547, 59914, 59244, 58538, 57798, 57022, 56212, 55368,
    54491, 53581, 52639, 51665, 50660, 49624, 48559, 47464,
    46341, 45190, 44011, 42806, 41576, 40320, 39040, 37736,
    36410, 35062, 33692, 32303, 30893, 29466, 28020, 26558,
    25080, 23586, 22078, 20557, 19024, 17479, 15924, 14359,
    12785, 11204, 9616, 8022, 6424, 4821, 3216, 1608,
    0, -1608, -3216, -4821, -6424, -8022, -9616, -11204,
    -12785, -14359, -15924, -17479, -19024, -20557, -22078, -23586,
    -25080, -26558, -28020, -29466, -30893, -32303, -33692, -35062,
    -36410, -37736, -39040, -40320, -41576, -42806, -44011, -45190,
    -46341, -47464, -48559, -49624, -50660, -51665, -52639, -53581,
    -54491, -55368, -56212, -57022, -57798, -58538, -59244, -59914,
    -60547, -61145, -61705, -62228, -62714, -63162, -63572, -63944,
    -64277, -64571, -64827, -65043, -65220, -65358, -65457, -65516,
    -65536, -65516, -65457, -65358, -65220, -65043, -64827, -64571,
    -64277, -63944, -63572, -63162, -62714, -62228, -61705, -61145,
    -60547, -59914, -59244, -58538, -57798, -57022, -56212, -55368,
    -54491, -53581, -52639, -51665, -50660, -49624, -48559, -47464,
    -46341, -45190, -44011, -42806, -41576, -40320, -39040, -37736,
    -36410, -35062, -33692, -32303, -30893, -29466, -28020, -26558,
    -25080, -23586, -22078, -20557, -19024, -17479, -15924, -14359,
    -12785, -11204, -9616, -8022, -6424, -4821, -3216, -1608,
};

static pr_u32 pr_abs_u32(pr_i32 value)
{
    if (value < 0) {
        return (pr_u32)(0u - (pr_u32)value);
    }
    return (pr_u32)value;
}

static pr_fixed pr_apply_signed_u32(pr_u32 magnitude, int neg)
{
    if (!neg) {
        if (magnitude > 0x7FFFFFFFu) {
            return (pr_fixed)INT_MAX;
        }
        return (pr_fixed)magnitude;
    }

    if (magnitude >= 0x80000000u) {
        return (pr_fixed)INT_MIN;
    }

    return (pr_fixed)(0u - magnitude);
}

static pr_u32 pr_ratio_to_fixed_u32(pr_u32 num, pr_u32 den, pr_u32 limit)
{
    pr_u32 int_part;
    pr_u32 rem;
    pr_u32 frac;
    int i;

    if (den == 0u) {
        return limit;
    }

    int_part = num / den;
    if (int_part > (limit >> PR_FIXED_SHIFT)) {
        return limit;
    }

    rem = num % den;
    frac = 0u;

    for (i = 0; i < 16; ++i) {
        rem <<= 1;
        frac <<= 1;
        if (rem >= den) {
            rem -= den;
            frac |= 1u;
        }
    }

    if ((int_part << PR_FIXED_SHIFT) > limit - frac) {
        return limit;
    }

    return (int_part << PR_FIXED_SHIFT) | frac;
}

pr_fixed pr_fixed_from_int(pr_i32 value)
{
    if (value > (INT_MAX / (pr_i32)PR_FIXED_ONE)) {
        return (pr_fixed)INT_MAX;
    }
    if (value < (INT_MIN / (pr_i32)PR_FIXED_ONE)) {
        return (pr_fixed)INT_MIN;
    }
    return (pr_fixed)(value * (pr_i32)PR_FIXED_ONE);
}

pr_i32 pr_fixed_to_int_floor(pr_fixed value)
{
    if (value >= 0) {
        return (pr_i32)(value >> PR_FIXED_SHIFT);
    }
    return (pr_i32)(-(((-value) + (PR_FIXED_ONE - 1)) >> PR_FIXED_SHIFT));
}

pr_i32 pr_fixed_to_int_round(pr_fixed value)
{
    if (value >= 0) {
        return (pr_i32)((value + PR_FIXED_HALF) >> PR_FIXED_SHIFT);
    }
    return (pr_i32)(-(((-value) + PR_FIXED_HALF) >> PR_FIXED_SHIFT));
}

pr_fixed pr_fixed_abs(pr_fixed value)
{
    if (value == (pr_fixed)INT_MIN) {
        return (pr_fixed)INT_MAX;
    }
    return (value < 0) ? (pr_fixed)(-value) : value;
}

pr_fixed pr_fixed_clamp(pr_fixed value, pr_fixed lo, pr_fixed hi)
{
    if (value < lo) {
        return lo;
    }
    if (value > hi) {
        return hi;
    }
    return value;
}

pr_fixed pr_fixed_mul(pr_fixed a, pr_fixed b)
{
#if LONG_MAX > 2147483647L
    long wide;

    wide = (((long)a) * ((long)b)) >> PR_FIXED_SHIFT;
    if (wide > (long)INT_MAX) {
        wide = (long)INT_MAX;
    }
    if (wide < (long)INT_MIN) {
        wide = (long)INT_MIN;
    }
    return (pr_fixed)wide;
#else
    pr_u32 ua;
    pr_u32 ub;
    pr_u32 a_hi;
    pr_u32 a_lo;
    pr_u32 b_hi;
    pr_u32 b_lo;
    pr_u32 acc;
    pr_u32 term;
    pr_u32 limit;
    int neg;

    neg = ((a < 0) ^ (b < 0)) ? 1 : 0;
    limit = neg ? 0x80000000u : 0x7FFFFFFFu;
    ua = pr_abs_u32(a);
    ub = pr_abs_u32(b);

    a_hi = ua >> 16;
    a_lo = ua & 0xFFFFu;
    b_hi = ub >> 16;
    b_lo = ub & 0xFFFFu;
    acc = 0u;

    if (a_hi != 0u && b_hi != 0u) {
        if (a_hi > ((limit >> 16) / b_hi)) {
            return pr_apply_signed_u32(limit, neg);
        }
        acc = (a_hi * b_hi) << 16;
    }

    if (a_hi != 0u && b_lo != 0u) {
        if (a_hi > ((limit - acc) / b_lo)) {
            return pr_apply_signed_u32(limit, neg);
        }
        acc += a_hi * b_lo;
    }

    if (a_lo != 0u && b_hi != 0u) {
        if (a_lo > ((limit - acc) / b_hi)) {
            return pr_apply_signed_u32(limit, neg);
        }
        acc += a_lo * b_hi;
    }

    term = (a_lo * b_lo) >> 16;
    if (term > (limit - acc)) {
        return pr_apply_signed_u32(limit, neg);
    }
    acc += term;

    return pr_apply_signed_u32(acc, neg);
#endif
}

pr_fixed pr_fixed_mul_int(pr_fixed a, pr_i32 b)
{
#if LONG_MAX > 2147483647L
    long wide;

    wide = ((long)a) * ((long)b);
    if (wide > (long)INT_MAX) {
        wide = (long)INT_MAX;
    }
    if (wide < (long)INT_MIN) {
        wide = (long)INT_MIN;
    }
    return (pr_fixed)wide;
#else
    pr_u32 ua;
    pr_u32 ub;
    pr_u32 acc;
    pr_u32 limit;
    int neg;

    neg = ((a < 0) ^ (b < 0)) ? 1 : 0;
    limit = neg ? 0x80000000u : 0x7FFFFFFFu;
    ua = pr_abs_u32(a);
    ub = pr_abs_u32(b);
    acc = 0u;

    while (ub > 0u) {
        if (ub & 1u) {
            if (ua > (limit - acc)) {
                return pr_apply_signed_u32(limit, neg);
            }
            acc += ua;
        }

        ub >>= 1;
        if (ub == 0u) {
            break;
        }

        if (ua > (limit - ua)) {
            ua = limit;
        } else {
            ua <<= 1;
        }
    }

    return pr_apply_signed_u32(acc, neg);
#endif
}

pr_fixed pr_fixed_div(pr_fixed a, pr_fixed b)
{
#if LONG_MAX > 2147483647L
    long wide;

    if (b == 0) {
        return (a < 0) ? (pr_fixed)INT_MIN : (pr_fixed)INT_MAX;
    }

    wide = (((long)a) << PR_FIXED_SHIFT) / (long)b;
    if (wide > (long)INT_MAX) {
        wide = (long)INT_MAX;
    }
    if (wide < (long)INT_MIN) {
        wide = (long)INT_MIN;
    }
    return (pr_fixed)wide;
#else
    pr_u32 ratio;
    pr_u32 limit;
    int neg;

    if (b == 0) {
        return (a < 0) ? (pr_fixed)INT_MIN : (pr_fixed)INT_MAX;
    }

    neg = ((a < 0) ^ (b < 0)) ? 1 : 0;
    limit = neg ? 0x80000000u : 0x7FFFFFFFu;
    ratio = pr_ratio_to_fixed_u32(pr_abs_u32(a), pr_abs_u32(b), limit);

    return pr_apply_signed_u32(ratio, neg);
#endif
}

pr_fixed pr_fixed_from_ratio(pr_i32 numerator, pr_i32 denominator)
{
    pr_u32 ratio;
    pr_u32 limit;
    int neg;

    if (denominator == 0) {
        return (numerator < 0) ? (pr_fixed)INT_MIN : (pr_fixed)INT_MAX;
    }

    neg = ((numerator < 0) ^ (denominator < 0)) ? 1 : 0;
    limit = neg ? 0x80000000u : 0x7FFFFFFFu;
    ratio = pr_ratio_to_fixed_u32(pr_abs_u32(numerator), pr_abs_u32(denominator), limit);

    return pr_apply_signed_u32(ratio, neg);
}

pr_fixed pr_fixed_lerp(pr_fixed a, pr_fixed b, pr_fixed t)
{
    return (pr_fixed)(a + pr_fixed_mul((pr_fixed)(b - a), t));
}

pr_fixed pr_fixed_sin_turns(pr_fixed turns)
{
    pr_fixed wrapped;
    long scaled;
    int index;

    wrapped = (pr_fixed)(turns % PR_FIXED_ONE);
    if (wrapped < 0) {
        wrapped = (pr_fixed)(wrapped + PR_FIXED_ONE);
    }

    scaled = ((long)wrapped * 256L + (long)PR_FIXED_HALF) >> PR_FIXED_SHIFT;
    index = (int)(scaled & 255L);
    return g_pr_sin_table[index];
}

pr_fixed pr_fixed_cos_turns(pr_fixed turns)
{
    return pr_fixed_sin_turns((pr_fixed)(turns + (PR_FIXED_ONE / 4)));
}
