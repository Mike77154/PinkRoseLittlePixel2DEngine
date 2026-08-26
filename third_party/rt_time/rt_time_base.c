#include "rt_time_base.h"

static rt_u64 rt_add_u64_sat(rt_u64 a, rt_u64 b, rt_u32* overflow_flag)
{
    if (RT_TIME_U64_MAX - a < b) {
        if (overflow_flag) *overflow_flag = 1u;
        return RT_TIME_U64_MAX;
    }
    return a + b;
}

static rt_u64 rt_mul_u64_u32_sat(rt_u64 a, rt_u32 b, rt_u32* overflow_flag)
{
    if (b == 0u) return (rt_u64)0;
    if (a > RT_TIME_U64_MAX / (rt_u64)b) {
        if (overflow_flag) *overflow_flag = 1u;
        return RT_TIME_U64_MAX;
    }
    return a * (rt_u64)b;
}

static rt_u32 rt_ratio_to_bits(rt_u64 numerator, rt_u64 denominator, rt_u32 bits)
{
    rt_u32 out;
    rt_u32 i;
    rt_u64 carry;

    if (denominator == (rt_u64)0) return 0u;

    out = 0u;
    for (i = 0u; i < bits; ++i) {
        carry = numerator >> 63;
        numerator <<= 1;
        out <<= 1;
        if (carry || numerator >= denominator) {
            numerator -= denominator;
            out |= 1u;
        }
    }
    return out;
}

static rt_u64 rt_scaled_small_nearest(rt_u64 fraction_value,
                                       rt_u32 fraction_bits,
                                       rt_u32 multiplier)
{
    rt_u64 result;
    rt_u64 whole;
    rt_u64 mask;
    rt_u64 frac;
    rt_u64 scaled_frac;

    if (fraction_bits == 0u) return (rt_u64)0;

    whole = fraction_value >> fraction_bits;
    if (whole > RT_TIME_U64_MAX / (rt_u64)multiplier) {
        return RT_TIME_U64_MAX;
    }
    result = whole * (rt_u64)multiplier;

    mask = (((rt_u64)1) << fraction_bits) - 1u;
    frac = fraction_value & mask;
    if (frac != 0u) {
        scaled_frac = frac * (rt_u64)multiplier;
        scaled_frac += ((rt_u64)1) << (fraction_bits - 1u);
        result = rt_add_u64_sat(result,
                                scaled_frac >> fraction_bits,
                                (rt_u32*)0);
    }
    return result;
}

#if (RT_TIME_FIXED_SHIFT == 16)
static rt_u64 rt_fixed_frac_mul_floor(rt_u32 frac, rt_u64 hz)
{
    rt_u64 high;
    rt_u64 low;

    high = hz >> 16;
    low = hz & 0xFFFFu;
    return ((rt_u64)frac * high) + ((((rt_u64)frac * low)) >> 16);
}

static rt_u64 rt_fixed_frac_mul_remainder(rt_u32 frac, rt_u64 hz)
{
    return (((rt_u64)frac) * (hz & 0xFFFFu)) & 0xFFFFu;
}
#else
static rt_u64 rt_fixed_frac_mul_floor(rt_u32 frac, rt_u64 hz)
{
    rt_u64 high;
    rt_u64 low;

    high = hz >> 32;
    low = hz & 0xFFFFFFFFu;
    return ((rt_u64)frac * high) + ((((rt_u64)frac * low)) >> 32);
}

static rt_u64 rt_fixed_frac_mul_remainder(rt_u32 frac, rt_u64 hz)
{
    return (((rt_u64)frac) * (hz & 0xFFFFFFFFu)) & 0xFFFFFFFFu;
}
#endif

static rt_u64 rt_ticks_to_fixed_bits(rt_u64 ticks, rt_u64 hz, rt_u32 bits)
{
    rt_u64 whole;
    rt_u64 rem;
    rt_u64 max_whole;

    if (hz == (rt_u64)0) return (rt_time_fixed)0;

    whole = ticks / hz;
    rem = ticks % hz;

    if (bits == 16u) {
        max_whole = 0xFFFFu;
        if (whole > max_whole) return (rt_u64)0xFFFFFFFFu;
        return (rt_u64)((whole << 16) | (rt_u64)rt_ratio_to_bits(rem, hz, 16u));
    }

    max_whole = 0xFFFFFFFFu;
    if (whole > max_whole) return (rt_u64)RT_TIME_U64_MAX;
    return (rt_u64)((whole << 32) | (rt_u64)rt_ratio_to_bits(rem, hz, 32u));
}

static rt_u64 rt_fixed_to_ticks_common(rt_u64 value, rt_u64 hz, int mode)
{
    rt_u64 whole;
    rt_u32 frac;
    rt_u64 result;
    rt_u64 rem;
    rt_u64 rounded;
    rt_u32 overflow;

    if (hz == (rt_u64)0) return (rt_u64)0;

    whole = value >> RT_TIME_FIXED_SHIFT;
    frac = (rt_u32)(value & ((((rt_u64)1) << RT_TIME_FIXED_SHIFT) - 1u));
    overflow = 0u;
    result = rt_mul_u64_u32_sat(whole, (rt_u32)hz, &overflow);

    if (hz > (rt_u64)RT_TIME_U32_MAX) {
        if (whole != 0u) {
            if (whole > RT_TIME_U64_MAX / hz) {
                return RT_TIME_U64_MAX;
            }
            result = whole * hz;
        } else {
            result = 0u;
        }
    }

    result = rt_add_u64_sat(result, rt_fixed_frac_mul_floor(frac, hz), &overflow);
    rem = rt_fixed_frac_mul_remainder(frac, hz);

    rounded = result;
    if (mode == 1 && rem != 0u) {
        rounded = rt_add_u64_sat(rounded, (rt_u64)1, &overflow);
    } else if (mode == 2) {
        if (rem >= (((rt_u64)1) << (RT_TIME_FIXED_SHIFT - 1))) {
            rounded = rt_add_u64_sat(rounded, (rt_u64)1, &overflow);
        }
    }

    if (overflow) return RT_TIME_U64_MAX;
    return rounded;
}

static rt_u64 rt_q32_frac_mul_floor(rt_u32 frac, rt_u64 hz)
{
    rt_u64 high;
    rt_u64 low;

    high = hz >> 32;
    low = hz & 0xFFFFFFFFu;
    return ((rt_u64)frac * high) + ((((rt_u64)frac * low)) >> 32);
}

static rt_u64 rt_q32_frac_mul_remainder(rt_u32 frac, rt_u64 hz)
{
    return (((rt_u64)frac) * (hz & 0xFFFFFFFFu)) & 0xFFFFFFFFu;
}

static rt_u64 rt_q32_32_to_ticks_common(rt_q32_32 value, rt_u64 hz, int mode)
{
    rt_u64 whole;
    rt_u32 frac;
    rt_u64 result;
    rt_u64 rem;
    rt_u32 overflow;

    if (hz == (rt_u64)0) return (rt_u64)0;

    whole = value >> 32;
    frac = (rt_u32)(value & 0xFFFFFFFFu);
    overflow = 0u;

    if (whole != 0u) {
        if (whole > RT_TIME_U64_MAX / hz) {
            return RT_TIME_U64_MAX;
        }
        result = whole * hz;
    } else {
        result = 0u;
    }

    result = rt_add_u64_sat(result, rt_q32_frac_mul_floor(frac, hz), &overflow);
    rem = rt_q32_frac_mul_remainder(frac, hz);

    if (mode == 1 && rem != 0u) {
        result = rt_add_u64_sat(result, (rt_u64)1, &overflow);
    } else if (mode == 2) {
        if (rem >= 0x80000000u) {
            result = rt_add_u64_sat(result, (rt_u64)1, &overflow);
        }
    }

    if (overflow) return RT_TIME_U64_MAX;
    return result;
}

const char* rt_time_status_string(rt_time_status status)
{
    switch (status) {
        case RT_TIME_OK: return "RT_TIME_OK";
        case RT_TIME_ERR_NULL_CONTEXT: return "RT_TIME_ERR_NULL_CONTEXT";
        case RT_TIME_ERR_NULL_SOURCE: return "RT_TIME_ERR_NULL_SOURCE";
        case RT_TIME_ERR_NULL_CALLBACK: return "RT_TIME_ERR_NULL_CALLBACK";
        case RT_TIME_ERR_BAD_FREQUENCY: return "RT_TIME_ERR_BAD_FREQUENCY";
        case RT_TIME_ERR_BAD_COUNTER_BITS: return "RT_TIME_ERR_BAD_COUNTER_BITS";
        case RT_TIME_ERR_NOT_INITIALIZED: return "RT_TIME_ERR_NOT_INITIALIZED";
        default: return "RT_TIME_ERR_UNKNOWN";
    }
}

rt_time_fixed rt_time_fixed_from_millis(rt_u32 millis)
{
    rt_u64 whole;
    rt_u64 rem;
    rt_u64 max_whole;

    whole = (rt_u64)millis / 1000u;
    rem = (rt_u64)millis % 1000u;

#if (RT_TIME_FIXED_SHIFT == 16)
    max_whole = 0xFFFFu;
    if (whole > max_whole) return (rt_time_fixed)0xFFFFFFFFu;
    return (rt_time_fixed)((whole << 16) | (rt_u64)rt_ratio_to_bits(rem, 1000u, 16u));
#else
    max_whole = 0xFFFFFFFFu;
    if (whole > max_whole) return (rt_time_fixed)RT_TIME_U64_MAX;
    return (rt_time_fixed)((whole << 32) | (rt_u64)rt_ratio_to_bits(rem, 1000u, 32u));
#endif
}

rt_time_fixed rt_time_fixed_from_micros(rt_u32 micros)
{
    rt_u64 whole;
    rt_u64 rem;
    rt_u64 max_whole;

    whole = (rt_u64)micros / 1000000u;
    rem = (rt_u64)micros % 1000000u;

#if (RT_TIME_FIXED_SHIFT == 16)
    max_whole = 0xFFFFu;
    if (whole > max_whole) return (rt_time_fixed)0xFFFFFFFFu;
    return (rt_time_fixed)((whole << 16) | (rt_u64)rt_ratio_to_bits(rem, 1000000u, 16u));
#else
    max_whole = 0xFFFFFFFFu;
    if (whole > max_whole) return (rt_time_fixed)RT_TIME_U64_MAX;
    return (rt_time_fixed)((whole << 32) | (rt_u64)rt_ratio_to_bits(rem, 1000000u, 32u));
#endif
}

rt_u64 rt_time_fixed_to_millis(rt_time_fixed value)
{
    return rt_scaled_small_nearest((rt_u64)value, RT_TIME_FIXED_SHIFT, 1000u);
}

rt_u64 rt_time_fixed_to_micros(rt_time_fixed value)
{
    return rt_scaled_small_nearest((rt_u64)value, RT_TIME_FIXED_SHIFT, 1000000u);
}

rt_u32 rt_time_fixed_whole_part(rt_time_fixed value)
{
    return (rt_u32)(((rt_u64)value) >> RT_TIME_FIXED_SHIFT);
}

rt_time_fixed rt_ticks_to_fixed(rt_u64 ticks, rt_u64 hz)
{
    return (rt_time_fixed)rt_ticks_to_fixed_bits(ticks, hz, RT_TIME_FIXED_SHIFT);
}

rt_u64 rt_fixed_to_ticks_floor(rt_time_fixed value, rt_u64 hz)
{
    return rt_fixed_to_ticks_common((rt_u64)value, hz, 0);
}

rt_u64 rt_fixed_to_ticks_ceil(rt_time_fixed value, rt_u64 hz)
{
    return rt_fixed_to_ticks_common((rt_u64)value, hz, 1);
}

rt_u64 rt_fixed_to_ticks_nearest(rt_time_fixed value, rt_u64 hz)
{
    return rt_fixed_to_ticks_common((rt_u64)value, hz, 2);
}

rt_q32_32 rt_ticks_to_q32_32(rt_u64 ticks, rt_u64 hz)
{
    return (rt_q32_32)rt_ticks_to_fixed_bits(ticks, hz, 32u);
}

rt_u64 rt_q32_32_to_ticks(rt_q32_32 value, rt_u64 hz)
{
    return rt_q32_32_to_ticks_common(value, hz, 2);
}

rt_u64 rt_q32_32_to_ticks_floor(rt_q32_32 value, rt_u64 hz)
{
    return rt_q32_32_to_ticks_common(value, hz, 0);
}

rt_u64 rt_q32_32_to_ticks_ceil(rt_q32_32 value, rt_u64 hz)
{
    return rt_q32_32_to_ticks_common(value, hz, 1);
}

rt_u64 rt_q32_32_to_millis(rt_q32_32 value)
{
    return rt_scaled_small_nearest(value, 32u, 1000u);
}

rt_u64 rt_q32_32_to_micros(rt_q32_32 value)
{
    return rt_scaled_small_nearest(value, 32u, 1000000u);
}

rt_u64 rt_ticks_from_millis_floor(rt_u64 hz, rt_u32 millis)
{
    rt_u32 overflow;
    rt_u64 product;

    overflow = 0u;
    product = rt_mul_u64_u32_sat(hz, millis, &overflow);
    if (overflow) return RT_TIME_U64_MAX;
    return product / 1000u;
}

rt_u64 rt_ticks_from_millis_ceil(rt_u64 hz, rt_u32 millis)
{
    rt_u32 overflow;
    rt_u64 product;

    overflow = 0u;
    product = rt_mul_u64_u32_sat(hz, millis, &overflow);
    if (overflow) return RT_TIME_U64_MAX;
    if ((product % 1000u) != 0u) {
        product = rt_add_u64_sat(product, 999u, &overflow);
        if (overflow) return RT_TIME_U64_MAX;
    }
    return product / 1000u;
}

rt_u64 rt_ticks_from_millis_exact(rt_u64 hz, rt_u32 millis)
{
    rt_u32 overflow;
    rt_u64 product;

    overflow = 0u;
    product = rt_mul_u64_u32_sat(hz, millis, &overflow);
    if (overflow) return RT_TIME_U64_MAX;
    product = rt_add_u64_sat(product, 500u, &overflow);
    if (overflow) return RT_TIME_U64_MAX;
    return product / 1000u;
}

rt_time_fixed rt_time_fixed_mul(rt_time_fixed a, rt_time_fixed b, rt_u32* overflow_flag)
{
#if (RT_TIME_FIXED_SHIFT == 16)
    rt_u64 wide;

    if (overflow_flag) *overflow_flag = 0u;
    wide = ((rt_u64)a * (rt_u64)b) >> 16;
    if (wide > (rt_u64)RT_TIME_FIXED_MAX) {
        if (overflow_flag) *overflow_flag = 1u;
        return RT_TIME_FIXED_MAX;
    }
    return (rt_time_fixed)wide;
#else
    rt_u64 ah;
    rt_u64 bh;
    rt_u32 al;
    rt_u32 bl;
    rt_u64 result;
    rt_u64 term0;
    rt_u64 term1;
    rt_u64 term2;
    rt_u64 term3;
    rt_u32 overflow;

    ah = ((rt_u64)a) >> 32;
    bh = ((rt_u64)b) >> 32;
    al = (rt_u32)(((rt_u64)a) & 0xFFFFFFFFu);
    bl = (rt_u32)(((rt_u64)b) & 0xFFFFFFFFu);

    overflow = 0u;
    term0 = ah * bh;
    if (term0 > 0xFFFFFFFFu) {
        if (overflow_flag) *overflow_flag = 1u;
        return RT_TIME_FIXED_MAX;
    }

    result = term0 << 32;
    term1 = ah * (rt_u64)bl;
    term2 = (rt_u64)al * bh;
    term3 = (((rt_u64)al) * (rt_u64)bl) >> 32;

    result = rt_add_u64_sat(result, term1, &overflow);
    result = rt_add_u64_sat(result, term2, &overflow);
    result = rt_add_u64_sat(result, term3, &overflow);

    if (overflow_flag) *overflow_flag = overflow;
    if (overflow) return RT_TIME_FIXED_MAX;
    return (rt_time_fixed)result;
#endif
}

rt_time_fixed rt_time_fixed_min(rt_time_fixed a, rt_time_fixed b)
{
    return (a < b) ? a : b;
}

rt_u64 rt_time_fixed_divmod(rt_time_fixed value,
                            rt_time_fixed divisor,
                            rt_time_fixed* remainder_out)
{
    rt_u64 quotient;
    rt_u64 remainder;

    if (divisor == (rt_time_fixed)0) {
        if (remainder_out) *remainder_out = (rt_time_fixed)0;
        return RT_TIME_U64_MAX;
    }

    quotient = ((rt_u64)value) / ((rt_u64)divisor);
    remainder = ((rt_u64)value) % ((rt_u64)divisor);

    if (remainder_out) *remainder_out = (rt_time_fixed)remainder;
    return quotient;
}

rt_time_phase rt_time_phase_from_fraction(rt_u64 numerator, rt_u64 denominator)
{
    return (rt_time_phase)rt_ratio_to_bits(numerator, denominator, 32u);
}
