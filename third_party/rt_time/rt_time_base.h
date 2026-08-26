#ifndef RT_TIME_BASE_H
#define RT_TIME_BASE_H

#ifdef __cplusplus
extern "C" {
#endif

#if defined(RT_TIME_NO_STDINT)
typedef unsigned char  rt_u8;
typedef unsigned short rt_u16;
typedef unsigned long  rt_u32;
typedef signed long    rt_i32;
typedef rt_time_u64    rt_u64;
typedef rt_time_i64    rt_i64;

#ifndef RT_TIME_U64_MAX
#define RT_TIME_U64_MAX ((rt_u64)~(rt_u64)0)
#endif
#ifndef RT_TIME_U32_MAX
#define RT_TIME_U32_MAX ((rt_u32)~(rt_u32)0)
#endif
#else
#include <stdint.h>
#include <limits.h>
typedef uint8_t  rt_u8;
typedef uint16_t rt_u16;
typedef uint32_t rt_u32;
typedef int32_t  rt_i32;
typedef uint64_t rt_u64;
typedef int64_t  rt_i64;
#ifndef RT_TIME_U64_MAX
#define RT_TIME_U64_MAX UINT64_MAX
#endif
#ifndef RT_TIME_U32_MAX
#define RT_TIME_U32_MAX UINT32_MAX
#endif
#endif

typedef rt_u64 rt_ticks;
typedef rt_u64 rt_q32_32;
typedef rt_u32 rt_q16_16;

#ifndef RT_TIME_FIXED_SHIFT
#define RT_TIME_FIXED_SHIFT 32
#endif

#if (RT_TIME_FIXED_SHIFT != 16) && (RT_TIME_FIXED_SHIFT != 32)
#error RT_TIME_FIXED_SHIFT must be 16 or 32
#endif

#if (RT_TIME_FIXED_SHIFT == 16)
typedef rt_q16_16 rt_time_fixed;
#define RT_TIME_FIXED_ONE ((rt_time_fixed)0x00010000UL)
#define RT_TIME_FIXED_MAX ((rt_time_fixed)0xFFFFFFFFUL)
#else
typedef rt_q32_32 rt_time_fixed;
#define RT_TIME_FIXED_ONE ((rt_time_fixed)(((rt_u64)1) << 32))
#define RT_TIME_FIXED_MAX RT_TIME_U64_MAX
#endif

typedef rt_u64        rt_time_tick_t;
typedef rt_time_fixed rt_time_delta_t;
typedef rt_u64        rt_time_frame_t;

typedef rt_u32 rt_time_phase;
#define RT_TIME_PHASE_MAX  ((rt_time_phase)0xFFFFFFFFUL)
#define RT_TIME_PHASE_HALF ((rt_time_phase)0x80000000UL)

#define RT_TIME_VERSION_MAJOR 4
#define RT_TIME_VERSION_MINOR 0
#define RT_TIME_VERSION_PATCH 0

typedef enum rt_time_status {
    RT_TIME_OK = 0,
    RT_TIME_ERR_NULL_CONTEXT,
    RT_TIME_ERR_NULL_SOURCE,
    RT_TIME_ERR_NULL_CALLBACK,
    RT_TIME_ERR_BAD_FREQUENCY,
    RT_TIME_ERR_BAD_COUNTER_BITS,
    RT_TIME_ERR_NOT_INITIALIZED
} rt_time_status;

typedef enum rt_time_rounding_mode {
    RT_TIME_ROUND_FLOOR = 0,
    RT_TIME_ROUND_NEAREST = 1,
    RT_TIME_ROUND_EXACT_ACCUMULATE = 2
} rt_time_rounding_mode;

typedef enum rt_time_regression_policy {
    RT_TIME_REGRESSION_CLAMP = 0,
    RT_TIME_REGRESSION_HOLD = 1,
    RT_TIME_REGRESSION_REJECT = 2
} rt_time_regression_policy;

typedef enum rt_time_domain {
    RT_TIME_DOMAIN_SIM = 0,
    RT_TIME_DOMAIN_HOST = 1
} rt_time_domain;

enum {
    RT_TIME_STATUS_BAD_CONFIG      = 1u << 0,
    RT_TIME_STATUS_WRAP            = 1u << 1,
    RT_TIME_STATUS_REGRESSION      = 1u << 2,
    RT_TIME_STATUS_OVERFLOW        = 1u << 3,
    RT_TIME_STATUS_CLAMPED         = 1u << 4,
    RT_TIME_STATUS_PAUSED_STEP     = 1u << 5,
    RT_TIME_STATUS_MIN_CLAMPED     = 1u << 6,
    RT_TIME_STATUS_MAX_CLAMPED     = 1u << 7,
    RT_TIME_STATUS_EXCESSIVE_DELTA = 1u << 8,
    RT_TIME_STATUS_MAX_UPDATES_HIT = 1u << 9,
    RT_TIME_STATUS_SLEEP_SKIPPED   = 1u << 10,
    RT_TIME_STATUS_UNDER_RUN       = 1u << 11,
    RT_TIME_STATUS_OVER_RUN        = 1u << 12,
    RT_TIME_STATUS_CATCH_UP        = 1u << 13,
    RT_TIME_STATUS_REJECTED_SAMPLE = 1u << 14
};

#define RT_TIME_STATUS_CLOCK_REGRESSED RT_TIME_STATUS_REGRESSION
#define RT_TIME_STATUS_DELTA_CLAMPED   RT_TIME_STATUS_CLAMPED
#define RT_TIME_STATUS_WRAP_DETECTED   RT_TIME_STATUS_WRAP

typedef struct rt_time_pacing_result {
    rt_u8         should_sleep;
    rt_u8         under_run;
    rt_u8         over_run;
    rt_u8         catch_up;
    rt_u8         over_budget;
    rt_time_fixed sleep_hint_fixed;
} rt_time_pacing_result;

typedef struct rt_time_step_result {
    rt_u64                machine_total_ticks;
    rt_time_fixed         real_total_fixed;
    rt_u64                tick_total;
    rt_u64                frame_total;
    rt_u64                raw_ticks_delta;
    rt_time_fixed         raw_real_delta_fixed;
    rt_time_fixed         sim_real_delta_fixed;
    rt_u64                ticks_advanced;
    rt_u64                frames_advanced;
    rt_time_phase         tick_phase_q0_32;
    rt_time_phase         frame_phase_q0_32;
    rt_u32                flags;

    rt_time_fixed         host_time;
    rt_time_fixed         sim_time;
    rt_time_fixed         raw_delta;
    rt_time_fixed         clamped_delta;
    rt_time_fixed         scheduled_delta;
    rt_time_fixed         accumulator;
    rt_time_fixed         residual_time;
    rt_time_fixed         target_step;
    rt_time_fixed         sleep_hint;
    rt_u32                anomaly_flags;
    rt_u32                updates_to_run;
    rt_u32                max_updates_per_frame;
    rt_time_frame_t       frame_index;
    rt_u32                frame_advance;
    rt_time_pacing_result pacing_result;
} rt_time_step_result;

#define RT_TIME_FIXED_FROM_INT(value) \
    ((rt_time_fixed)((rt_u64)(value) << RT_TIME_FIXED_SHIFT))
#define RT_TIME_Q32_32_FROM_INT(value) \
    ((rt_q32_32)((rt_u64)(value) << 32))
#define RT_TIME_Q16_16_FROM_INT(value) \
    ((rt_q16_16)((rt_u32)(value) << 16))

const char*    rt_time_status_string(rt_time_status status);

rt_time_fixed  rt_time_fixed_from_millis(rt_u32 millis);
rt_time_fixed  rt_time_fixed_from_micros(rt_u32 micros);
rt_u64         rt_time_fixed_to_millis(rt_time_fixed value);
rt_u64         rt_time_fixed_to_micros(rt_time_fixed value);
rt_u32         rt_time_fixed_whole_part(rt_time_fixed value);

rt_time_fixed  rt_ticks_to_fixed(rt_u64 ticks, rt_u64 hz);
rt_u64         rt_fixed_to_ticks_floor(rt_time_fixed value, rt_u64 hz);
rt_u64         rt_fixed_to_ticks_ceil(rt_time_fixed value, rt_u64 hz);
rt_u64         rt_fixed_to_ticks_nearest(rt_time_fixed value, rt_u64 hz);

rt_q32_32      rt_ticks_to_q32_32(rt_u64 ticks, rt_u64 hz);
rt_u64         rt_q32_32_to_ticks(rt_q32_32 value, rt_u64 hz);
rt_u64         rt_q32_32_to_ticks_floor(rt_q32_32 value, rt_u64 hz);
rt_u64         rt_q32_32_to_ticks_ceil(rt_q32_32 value, rt_u64 hz);
rt_u64         rt_q32_32_to_millis(rt_q32_32 value);
rt_u64         rt_q32_32_to_micros(rt_q32_32 value);

rt_u64         rt_ticks_from_millis_floor(rt_u64 hz, rt_u32 millis);
rt_u64         rt_ticks_from_millis_ceil(rt_u64 hz, rt_u32 millis);
rt_u64         rt_ticks_from_millis_exact(rt_u64 hz, rt_u32 millis);

rt_time_fixed  rt_time_fixed_mul(rt_time_fixed a, rt_time_fixed b, rt_u32* overflow_flag);
rt_time_fixed  rt_time_fixed_min(rt_time_fixed a, rt_time_fixed b);
rt_u64         rt_time_fixed_divmod(rt_time_fixed value, rt_time_fixed divisor, rt_time_fixed* remainder_out);
rt_time_phase  rt_time_phase_from_fraction(rt_u64 numerator, rt_u64 denominator);

#ifdef __cplusplus
}
#endif

#endif
