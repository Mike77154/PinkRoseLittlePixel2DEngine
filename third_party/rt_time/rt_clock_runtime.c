#include "rt_clock_runtime.h"

#include <string.h>

static rt_u64 rt_runtime_add_u64_sat(rt_u64 a, rt_u64 b, rt_u32* overflow_flag)
{
    if (RT_TIME_U64_MAX - a < b) {
        if (overflow_flag) *overflow_flag = 1u;
        return RT_TIME_U64_MAX;
    }
    return a + b;
}

static rt_u64 rt_runtime_mul_u64_u32_sat(rt_u64 a, rt_u32 b, rt_u32* overflow_flag)
{
    if (b == 0u) return (rt_u64)0;
    if (a > RT_TIME_U64_MAX / (rt_u64)b) {
        if (overflow_flag) *overflow_flag = 1u;
        return RT_TIME_U64_MAX;
    }
    return a * (rt_u64)b;
}

static rt_time_fixed rt_runtime_phase_to_fixed(rt_time_phase phase_q0_32)
{
#if (RT_TIME_FIXED_SHIFT == 16)
    return (rt_time_fixed)(phase_q0_32 >> 16);
#else
    return (rt_time_fixed)((rt_u64)phase_q0_32);
#endif
}

static void rt_clock_runtime_zero(rt_clock_runtime* runtime)
{
    if (!runtime) return;
    memset(runtime, 0, sizeof(*runtime));
    runtime->last_status = RT_TIME_ERR_NOT_INITIALIZED;
}

static void rt_clock_runtime_channel_reset(rt_clock_channel* channel)
{
    if (!channel) return;
    channel->total = 0u;
    channel->residual = 0u;
    channel->phase_q0_32 = 0u;
}

static rt_u64 rt_clock_runtime_channel_advance(rt_clock_channel* channel,
                                               rt_u64 delta_ticks,
                                               rt_u64 source_hz,
                                               rt_u32* io_flags)
{
    rt_u64 whole;
    rt_u64 rem_ticks;
    rt_u64 base_advanced;
    rt_u64 fraction_product;
    rt_u64 numerator;
    rt_u64 advanced;
    rt_u32 overflow;

    if (!channel) return (rt_u64)0;
    if (channel->hz == 0u || source_hz == (rt_u64)0) {
        channel->phase_q0_32 = 0u;
        channel->residual = 0u;
        return (rt_u64)0;
    }

    whole = delta_ticks / source_hz;
    rem_ticks = delta_ticks % source_hz;
    overflow = 0u;

    base_advanced = rt_runtime_mul_u64_u32_sat(whole, channel->hz, &overflow);
    fraction_product = rt_runtime_mul_u64_u32_sat(rem_ticks, channel->hz, &overflow);

    advanced = base_advanced;
    if (channel->rounding == RT_TIME_ROUND_EXACT_ACCUMULATE) {
        numerator = rt_runtime_add_u64_sat(channel->residual, fraction_product, &overflow);
        advanced = rt_runtime_add_u64_sat(advanced, numerator / source_hz, &overflow);
        channel->residual = numerator % source_hz;
        channel->phase_q0_32 = rt_time_phase_from_fraction(channel->residual, source_hz);
    } else if (channel->rounding == RT_TIME_ROUND_NEAREST) {
        numerator = rt_runtime_add_u64_sat(fraction_product, source_hz >> 1, &overflow);
        advanced = rt_runtime_add_u64_sat(advanced, numerator / source_hz, &overflow);
        channel->residual = 0u;
        channel->phase_q0_32 = 0u;
    } else {
        advanced = rt_runtime_add_u64_sat(advanced, fraction_product / source_hz, &overflow);
        channel->residual = 0u;
        channel->phase_q0_32 = 0u;
    }

    channel->total = rt_runtime_add_u64_sat(channel->total, advanced, &overflow);
    if (overflow && io_flags) {
        *io_flags |= RT_TIME_STATUS_OVERFLOW;
    }
    return advanced;
}

static rt_time_fixed rt_clock_runtime_compute_drift(const rt_clock_runtime* runtime)
{
    const rt_clock_channel* channel;
    rt_time_fixed phase_fixed;
    rt_time_fixed period_fixed;
    rt_u32 overflow;

    if (!runtime) return (rt_time_fixed)0;

    channel = (runtime->tick.hz != 0u) ? &runtime->tick : &runtime->frame;
    if (channel->hz == 0u || channel->phase_q0_32 == 0u) {
        return (rt_time_fixed)0;
    }

    phase_fixed = rt_runtime_phase_to_fixed(channel->phase_q0_32);
    period_fixed = rt_ticks_to_fixed(1u, channel->hz);
    overflow = 0u;
    return rt_time_fixed_mul(phase_fixed, period_fixed, &overflow);
}

void rt_clock_runtime_config_default(rt_clock_runtime_config* cfg)
{
    if (!cfg) return;
    cfg->tick_hz = 0u;
    cfg->frame_hz = 0u;
    cfg->tick_rounding = RT_TIME_ROUND_EXACT_ACCUMULATE;
    cfg->frame_rounding = RT_TIME_ROUND_EXACT_ACCUMULATE;
}

rt_time_status rt_clock_runtime_init(rt_clock_runtime* runtime,
                                     const rt_clock_source* src,
                                     const rt_clock_runtime_config* cfg)
{
    rt_clock_runtime_config local_cfg;
    rt_time_status status;

    if (!runtime) return RT_TIME_ERR_NULL_CONTEXT;

    rt_clock_runtime_zero(runtime);
    if (cfg) {
        local_cfg = *cfg;
    } else {
        rt_clock_runtime_config_default(&local_cfg);
    }

    status = rt_clock_core_init(&runtime->core, src);
    if (status != RT_TIME_OK) {
        runtime->status_flags |= runtime->core.status_flags;
        runtime->last_status = status;
        return status;
    }

    runtime->tick.hz = local_cfg.tick_hz;
    runtime->tick.rounding = local_cfg.tick_rounding;
    runtime->frame.hz = local_cfg.frame_hz;
    runtime->frame.rounding = local_cfg.frame_rounding;
    runtime->initialized = 1u;
    runtime->last_status = RT_TIME_OK;
    return RT_TIME_OK;
}

rt_time_status rt_clock_runtime_reset(rt_clock_runtime* runtime)
{
    rt_time_status status;

    if (!runtime) return RT_TIME_ERR_NULL_CONTEXT;
    status = rt_clock_core_reset(&runtime->core);
    if (status != RT_TIME_OK) {
        runtime->initialized = 0u;
        runtime->last_status = status;
        return status;
    }

    rt_clock_runtime_channel_reset(&runtime->tick);
    rt_clock_runtime_channel_reset(&runtime->frame);
    runtime->update_total = 0u;
    runtime->last_raw_ticks_delta = 0u;
    runtime->last_ticks_advanced = 0u;
    runtime->last_frames_advanced = 0u;
    runtime->last_raw_real_delta_fixed = (rt_time_fixed)0;
    runtime->drift_estimate_fixed = (rt_time_fixed)0;
    runtime->status_flags = 0u;
    runtime->last_step_flags = 0u;
    runtime->initialized = 1u;
    runtime->last_status = RT_TIME_OK;
    return RT_TIME_OK;
}

static rt_time_status rt_clock_runtime_finish_step(rt_clock_runtime* runtime,
                                                   const rt_time_step_result* core_step,
                                                   rt_time_step_result* out_result)
{
    rt_u32 flags;
    rt_u32 overflow;
    rt_time_step_result local_out;

    flags = core_step ? core_step->flags : 0u;
    overflow = 0u;

    runtime->update_total = rt_runtime_add_u64_sat(runtime->update_total, 1u, &overflow);
    runtime->last_raw_ticks_delta = core_step ? core_step->raw_ticks_delta : 0u;
    runtime->last_raw_real_delta_fixed = core_step ? core_step->raw_real_delta_fixed : (rt_time_fixed)0;
    runtime->last_ticks_advanced = rt_clock_runtime_channel_advance(&runtime->tick,
                                                                    runtime->last_raw_ticks_delta,
                                                                    runtime->core.src.counter_hz,
                                                                    &flags);
    runtime->last_frames_advanced = rt_clock_runtime_channel_advance(&runtime->frame,
                                                                     runtime->last_raw_ticks_delta,
                                                                     runtime->core.src.counter_hz,
                                                                     &flags);
    runtime->drift_estimate_fixed = rt_clock_runtime_compute_drift(runtime);
    if (overflow) {
        flags |= RT_TIME_STATUS_OVERFLOW;
    }

    runtime->last_step_flags = flags;
    runtime->status_flags |= flags;
    runtime->last_status = RT_TIME_OK;

    if (out_result) {
        local_out = *core_step;
        local_out.tick_total = runtime->tick.total;
        local_out.frame_total = runtime->frame.total;
        local_out.ticks_advanced = runtime->last_ticks_advanced;
        local_out.frames_advanced = runtime->last_frames_advanced;
        local_out.tick_phase_q0_32 = runtime->tick.phase_q0_32;
        local_out.frame_phase_q0_32 = runtime->frame.phase_q0_32;
        local_out.flags = flags;
        *out_result = local_out;
    }

    return RT_TIME_OK;
}

rt_time_status rt_clock_runtime_step(rt_clock_runtime* runtime,
                                     rt_time_step_result* out_result)
{
    rt_time_step_result core_step;
    rt_time_status status;

    if (!runtime) return RT_TIME_ERR_NULL_CONTEXT;
    if (!runtime->initialized) {
        runtime->last_status = RT_TIME_ERR_NOT_INITIALIZED;
        return runtime->last_status;
    }

    status = rt_clock_core_step(&runtime->core, &core_step);
    if (status != RT_TIME_OK) {
        runtime->last_status = status;
        return status;
    }
    return rt_clock_runtime_finish_step(runtime, &core_step, out_result);
}

rt_time_status rt_clock_runtime_step_counter(rt_clock_runtime* runtime,
                                             rt_u64 counter_sample,
                                             rt_time_step_result* out_result)
{
    rt_time_step_result core_step;
    rt_time_status status;

    if (!runtime) return RT_TIME_ERR_NULL_CONTEXT;
    if (!runtime->initialized) {
        runtime->last_status = RT_TIME_ERR_NOT_INITIALIZED;
        return runtime->last_status;
    }

    status = rt_clock_core_step_counter(&runtime->core, counter_sample, &core_step);
    if (status != RT_TIME_OK) {
        runtime->last_status = status;
        return status;
    }
    return rt_clock_runtime_finish_step(runtime, &core_step, out_result);
}

rt_time_status rt_clock_runtime_step_delta(rt_clock_runtime* runtime,
                                           rt_u64 counter_delta,
                                           rt_time_step_result* out_result)
{
    rt_time_step_result core_step;
    rt_time_status status;

    if (!runtime) return RT_TIME_ERR_NULL_CONTEXT;
    if (!runtime->initialized) {
        runtime->last_status = RT_TIME_ERR_NOT_INITIALIZED;
        return runtime->last_status;
    }

    status = rt_clock_core_step_delta(&runtime->core, counter_delta, &core_step);
    if (status != RT_TIME_OK) {
        runtime->last_status = status;
        return status;
    }
    return rt_clock_runtime_finish_step(runtime, &core_step, out_result);
}

void rt_clock_runtime_clear_status_flags(rt_clock_runtime* runtime, rt_u32 mask)
{
    if (!runtime) return;
    runtime->status_flags &= ~mask;
    rt_clock_core_clear_status_flags(&runtime->core, mask);
}

int rt_clock_runtime_is_valid(const rt_clock_runtime* runtime)
{
    return runtime ? (runtime->initialized != 0u) : 0;
}

rt_u64 rt_clock_runtime_tick_total(const rt_clock_runtime* runtime)
{
    return runtime ? runtime->tick.total : (rt_u64)0;
}

rt_u64 rt_clock_runtime_frame_total(const rt_clock_runtime* runtime)
{
    return runtime ? runtime->frame.total : (rt_u64)0;
}

rt_time_phase rt_clock_runtime_tick_phase_q0_32(const rt_clock_runtime* runtime)
{
    return runtime ? runtime->tick.phase_q0_32 : (rt_time_phase)0;
}

rt_time_phase rt_clock_runtime_frame_phase_q0_32(const rt_clock_runtime* runtime)
{
    return runtime ? runtime->frame.phase_q0_32 : (rt_time_phase)0;
}

rt_u64 rt_clock_runtime_update_total(const rt_clock_runtime* runtime)
{
    return runtime ? runtime->update_total : (rt_u64)0;
}

rt_u64 rt_clock_runtime_last_ticks_advanced(const rt_clock_runtime* runtime)
{
    return runtime ? runtime->last_ticks_advanced : (rt_u64)0;
}

rt_u64 rt_clock_runtime_last_frames_advanced(const rt_clock_runtime* runtime)
{
    return runtime ? runtime->last_frames_advanced : (rt_u64)0;
}

rt_time_fixed rt_clock_runtime_last_raw_real_delta_fixed(const rt_clock_runtime* runtime)
{
    return runtime ? runtime->last_raw_real_delta_fixed : (rt_time_fixed)0;
}

rt_time_fixed rt_clock_runtime_drift_estimate_fixed(const rt_clock_runtime* runtime)
{
    return runtime ? runtime->drift_estimate_fixed : (rt_time_fixed)0;
}

rt_u32 rt_clock_runtime_status_flags(const rt_clock_runtime* runtime)
{
    return runtime ? runtime->status_flags : 0u;
}

rt_time_status rt_clock_runtime_last_status(const rt_clock_runtime* runtime)
{
    return runtime ? runtime->last_status : RT_TIME_ERR_NULL_CONTEXT;
}
