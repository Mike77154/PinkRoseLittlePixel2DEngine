#include "rt_clock_core.h"

#include <string.h>

static rt_u64 rt_core_add_u64_sat(rt_u64 a, rt_u64 b, rt_u32* overflow_flag)
{
    if (RT_TIME_U64_MAX - a < b) {
        if (overflow_flag) *overflow_flag = 1u;
        return RT_TIME_U64_MAX;
    }
    return a + b;
}

static rt_time_fixed rt_core_add_fixed_sat(rt_time_fixed a,
                                           rt_time_fixed b,
                                           rt_u32* overflow_flag)
{
#if (RT_TIME_FIXED_SHIFT == 16)
    rt_u64 wide;

    wide = (rt_u64)a + (rt_u64)b;
    if (wide > (rt_u64)RT_TIME_FIXED_MAX) {
        if (overflow_flag) *overflow_flag = 1u;
        return RT_TIME_FIXED_MAX;
    }
    return (rt_time_fixed)wide;
#else
    return (rt_time_fixed)rt_core_add_u64_sat((rt_u64)a, (rt_u64)b, overflow_flag);
#endif
}

static int rt_clock_source_valid(const rt_clock_source* src)
{
    if (!src) return 0;
    if (!src->get_counter) return 0;
    if (src->counter_hz == (rt_u64)0) return 0;
    if (src->counter_bits == 0u || src->counter_bits > 64u) return 0;
    return 1;
}

static rt_u64 rt_clock_counter_mask(rt_u8 bits)
{
    if (bits >= 64u) return RT_TIME_U64_MAX;
    return (((rt_u64)1) << bits) - 1u;
}

static void rt_clock_zero_result(rt_time_step_result* out_result)
{
    if (!out_result) return;
    memset(out_result, 0, sizeof(*out_result));
}

static void rt_clock_finalize_step(rt_clock_core* core,
                                   rt_u64 delta_ticks,
                                   rt_u32 step_flags,
                                   rt_time_step_result* out_result)
{
    rt_u32 overflow;
    rt_time_fixed delta_fixed;

    overflow = 0u;
    core->machine_total_ticks = rt_core_add_u64_sat(core->machine_total_ticks,
                                                    delta_ticks,
                                                    &overflow);

    delta_fixed = rt_ticks_to_fixed(delta_ticks, core->src.counter_hz);
    core->last_raw_ticks_delta = delta_ticks;
    core->last_real_delta_fixed = delta_fixed;
    if (delta_fixed > core->max_delta_seen) {
        core->max_delta_seen = delta_fixed;
    }

    core->real_total_fixed = rt_core_add_fixed_sat(core->real_total_fixed,
                                                   delta_fixed,
                                                   &overflow);
    if (overflow) {
        step_flags |= RT_TIME_STATUS_OVERFLOW;
    }

    core->last_step_flags = step_flags;
    core->status_flags |= step_flags;
    core->last_status = RT_TIME_OK;

    if (out_result) {
        rt_clock_zero_result(out_result);
        out_result->machine_total_ticks = core->machine_total_ticks;
        out_result->real_total_fixed = core->real_total_fixed;
        out_result->raw_ticks_delta = delta_ticks;
        out_result->raw_real_delta_fixed = delta_fixed;
        out_result->sim_real_delta_fixed = delta_fixed;
        out_result->host_time = core->real_total_fixed;
        out_result->raw_delta = delta_fixed;
        out_result->clamped_delta = delta_fixed;
        out_result->scheduled_delta = delta_fixed;
        out_result->flags = step_flags;
        out_result->anomaly_flags = step_flags;
    }
}

void rt_clock_source_default(rt_clock_source* src)
{
    if (!src) return;
    memset(src, 0, sizeof(*src));
    src->counter_bits = 64u;
    src->regression_policy = (rt_u8)RT_TIME_REGRESSION_HOLD;
}

rt_time_status rt_clock_core_init(rt_clock_core* core, const rt_clock_source* src)
{
    rt_u64 initial_counter;

    if (!core) return RT_TIME_ERR_NULL_CONTEXT;

    memset(core, 0, sizeof(*core));
    core->last_status = RT_TIME_ERR_NOT_INITIALIZED;

    if (!src) {
        core->status_flags |= RT_TIME_STATUS_BAD_CONFIG;
        core->last_status = RT_TIME_ERR_NULL_SOURCE;
        return core->last_status;
    }

    if (!src->get_counter) {
        core->status_flags |= RT_TIME_STATUS_BAD_CONFIG;
        core->last_status = RT_TIME_ERR_NULL_CALLBACK;
        return core->last_status;
    }

    if (src->counter_hz == (rt_u64)0) {
        core->status_flags |= RT_TIME_STATUS_BAD_CONFIG;
        core->last_status = RT_TIME_ERR_BAD_FREQUENCY;
        return core->last_status;
    }

    if (src->counter_bits == 0u || src->counter_bits > 64u) {
        core->status_flags |= RT_TIME_STATUS_BAD_CONFIG;
        core->last_status = RT_TIME_ERR_BAD_COUNTER_BITS;
        return core->last_status;
    }

    core->src = *src;
    core->counter_mask = rt_clock_counter_mask(src->counter_bits);
    initial_counter = src->get_counter(src->user) & core->counter_mask;
    core->start_counter = initial_counter;
    core->last_counter = initial_counter;
    core->initialized = 1u;
    core->last_status = RT_TIME_OK;
    return RT_TIME_OK;
}

rt_time_status rt_clock_core_reset(rt_clock_core* core)
{
    rt_u64 initial_counter;

    if (!core) return RT_TIME_ERR_NULL_CONTEXT;
    if (!rt_clock_source_valid(&core->src)) {
        core->initialized = 0u;
        core->status_flags |= RT_TIME_STATUS_BAD_CONFIG;
        core->last_status = RT_TIME_ERR_NOT_INITIALIZED;
        return core->last_status;
    }

    initial_counter = core->src.get_counter(core->src.user) & core->counter_mask;
    core->start_counter = initial_counter;
    core->last_counter = initial_counter;
    core->machine_total_ticks = 0u;
    core->real_total_fixed = (rt_time_fixed)0;
    core->last_real_delta_fixed = (rt_time_fixed)0;
    core->last_raw_ticks_delta = 0u;
    core->num_wraps = 0u;
    core->num_regressions = 0u;
    core->max_delta_seen = (rt_time_fixed)0;
    core->status_flags = 0u;
    core->last_step_flags = 0u;
    core->initialized = 1u;
    core->last_status = RT_TIME_OK;
    return RT_TIME_OK;
}

rt_time_status rt_clock_core_step(rt_clock_core* core, rt_time_step_result* out_result)
{
    rt_u64 sample;

    if (!core) return RT_TIME_ERR_NULL_CONTEXT;
    if (!core->initialized || !rt_clock_source_valid(&core->src)) {
        core->last_status = RT_TIME_ERR_NOT_INITIALIZED;
        return core->last_status;
    }

    sample = core->src.get_counter(core->src.user);
    return rt_clock_core_step_counter(core, sample, out_result);
}

rt_time_status rt_clock_core_step_counter(rt_clock_core* core,
                                          rt_u64 counter_sample,
                                          rt_time_step_result* out_result)
{
    rt_u64 sample;
    rt_u64 delta_ticks;
    rt_u64 accepted_counter;
    rt_u32 step_flags;
    rt_u32 overflow_reg;
    rt_u8 policy;

    if (!core) return RT_TIME_ERR_NULL_CONTEXT;
    if (!core->initialized || !rt_clock_source_valid(&core->src)) {
        core->last_status = RT_TIME_ERR_NOT_INITIALIZED;
        rt_clock_zero_result(out_result);
        return core->last_status;
    }

    sample = counter_sample & core->counter_mask;
    delta_ticks = 0u;
    accepted_counter = sample;
    step_flags = 0u;
    overflow_reg = 0u;
    policy = core->src.regression_policy;

    if (core->src.counter_bits == 64u) {
        if (sample >= core->last_counter) {
            delta_ticks = sample - core->last_counter;
            accepted_counter = sample;
        } else {
            step_flags |= RT_TIME_STATUS_REGRESSION;
            core->num_regressions = rt_core_add_u64_sat(core->num_regressions,
                                                        1u,
                                                        &overflow_reg);
            if (overflow_reg) {
                step_flags |= RT_TIME_STATUS_OVERFLOW;
            }

            if (policy == (rt_u8)RT_TIME_REGRESSION_CLAMP) {
                accepted_counter = sample;
            } else {
                accepted_counter = core->last_counter;
                if (policy == (rt_u8)RT_TIME_REGRESSION_REJECT) {
                    step_flags |= RT_TIME_STATUS_REJECTED_SAMPLE;
                }
            }
            delta_ticks = 0u;
        }
    } else {
        if (sample >= core->last_counter) {
            delta_ticks = sample - core->last_counter;
        } else {
            rt_u32 overflow_wrap;
            step_flags |= RT_TIME_STATUS_WRAP;
            delta_ticks = (core->counter_mask - core->last_counter) + 1u + sample;
            overflow_wrap = 0u;
            core->num_wraps = rt_core_add_u64_sat(core->num_wraps, 1u, &overflow_wrap);
            if (overflow_wrap) {
                step_flags |= RT_TIME_STATUS_OVERFLOW;
            }
        }
        accepted_counter = sample;
    }

    core->last_counter = accepted_counter;
    rt_clock_finalize_step(core, delta_ticks, step_flags, out_result);
    return RT_TIME_OK;
}

rt_time_status rt_clock_core_step_delta(rt_clock_core* core,
                                        rt_u64 counter_delta,
                                        rt_time_step_result* out_result)
{
    rt_u32 step_flags;
    rt_u32 overflow;

    if (!core) return RT_TIME_ERR_NULL_CONTEXT;
    if (!core->initialized || !rt_clock_source_valid(&core->src)) {
        core->last_status = RT_TIME_ERR_NOT_INITIALIZED;
        rt_clock_zero_result(out_result);
        return core->last_status;
    }

    step_flags = 0u;
    overflow = 0u;

    if (core->src.counter_bits < 64u) {
        rt_u64 wraps;
        rt_u64 delta_mod;
        rt_u64 last_value;

        last_value = core->last_counter;
        wraps = counter_delta >> core->src.counter_bits;
        delta_mod = counter_delta & core->counter_mask;
        if (delta_mod > (core->counter_mask - last_value)) {
            wraps = rt_core_add_u64_sat(wraps, 1u, &overflow);
        }
        if (wraps != 0u) {
            step_flags |= RT_TIME_STATUS_WRAP;
            core->num_wraps = rt_core_add_u64_sat(core->num_wraps, wraps, &overflow);
        }
        core->last_counter = (last_value + delta_mod) & core->counter_mask;
    } else {
        if (RT_TIME_U64_MAX - core->last_counter < counter_delta) {
            step_flags |= RT_TIME_STATUS_OVERFLOW;
            core->last_counter = RT_TIME_U64_MAX;
        } else {
            core->last_counter += counter_delta;
        }
    }

    if (overflow) {
        step_flags |= RT_TIME_STATUS_OVERFLOW;
    }

    rt_clock_finalize_step(core, counter_delta, step_flags, out_result);
    return RT_TIME_OK;
}

void rt_clock_core_clear_status_flags(rt_clock_core* core, rt_u32 mask)
{
    if (!core) return;
    core->status_flags &= ~mask;
}

int rt_clock_core_is_valid(const rt_clock_core* core)
{
    return core ? (core->initialized != 0u) : 0;
}

rt_u64 rt_clock_core_machine_total_ticks(const rt_clock_core* core)
{
    return core ? core->machine_total_ticks : (rt_u64)0;
}

rt_time_fixed rt_clock_core_real_total_fixed(const rt_clock_core* core)
{
    return core ? core->real_total_fixed : (rt_time_fixed)0;
}

rt_time_fixed rt_clock_core_last_real_delta_fixed(const rt_clock_core* core)
{
    return core ? core->last_real_delta_fixed : (rt_time_fixed)0;
}

rt_u64 rt_clock_core_last_raw_ticks_delta(const rt_clock_core* core)
{
    return core ? core->last_raw_ticks_delta : (rt_u64)0;
}

rt_u64 rt_clock_core_num_wraps(const rt_clock_core* core)
{
    return core ? core->num_wraps : (rt_u64)0;
}

rt_u64 rt_clock_core_num_regressions(const rt_clock_core* core)
{
    return core ? core->num_regressions : (rt_u64)0;
}

rt_time_fixed rt_clock_core_max_delta_seen(const rt_clock_core* core)
{
    return core ? core->max_delta_seen : (rt_time_fixed)0;
}

rt_u32 rt_clock_core_status_flags(const rt_clock_core* core)
{
    return core ? core->status_flags : 0u;
}

rt_time_status rt_clock_core_last_status(const rt_clock_core* core)
{
    return core ? core->last_status : RT_TIME_ERR_NULL_CONTEXT;
}
