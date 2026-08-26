#include "rt_time.h"

#include <string.h>

static rt_u64 rt_time_add_u64_sat(rt_u64 a, rt_u64 b, rt_u32* overflow_flag)
{
    if (RT_TIME_U64_MAX - a < b) {
        if (overflow_flag) *overflow_flag = 1u;
        return RT_TIME_U64_MAX;
    }
    return a + b;
}

static rt_time_fixed rt_time_add_fixed_sat(rt_time_fixed a,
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
    return (rt_time_fixed)rt_time_add_u64_sat((rt_u64)a, (rt_u64)b, overflow_flag);
#endif
}

static rt_time_fixed rt_time_scale_fixed_sat(rt_time_fixed value,
                                             rt_u32 multiplier,
                                             rt_u32* overflow_flag)
{
#if (RT_TIME_FIXED_SHIFT == 16)
    rt_u64 wide;

    if (multiplier == 0u) return (rt_time_fixed)0;
    wide = (rt_u64)value * (rt_u64)multiplier;
    if (wide > (rt_u64)RT_TIME_FIXED_MAX) {
        if (overflow_flag) *overflow_flag = 1u;
        return RT_TIME_FIXED_MAX;
    }
    return (rt_time_fixed)wide;
#else
    if (multiplier == 0u) return (rt_time_fixed)0;
    if ((rt_u64)value > RT_TIME_U64_MAX / (rt_u64)multiplier) {
        if (overflow_flag) *overflow_flag = 1u;
        return RT_TIME_FIXED_MAX;
    }
    return (rt_time_fixed)(((rt_u64)value) * (rt_u64)multiplier);
#endif
}

static rt_u64 rt_time_source_mask(rt_u8 bits)
{
    if (bits >= 64u) return RT_TIME_U64_MAX;
    return (((rt_u64)1) << bits) - 1u;
}

static rt_u64 rt_time_manual_counter_callback(void* user)
{
    rt_time_manual_source* manual;

    manual = (rt_time_manual_source*)user;
    return manual ? manual->counter : (rt_u64)0;
}

static void rt_time_apply_default_config(rt_time_context* ctx)
{
    if (!ctx) return;

    ctx->scale_fixed = RT_TIME_FIXED_ONE;
    ctx->max_step_fixed = rt_time_fixed_from_millis(RT_TIME_DEFAULT_MAX_DELTA_MILLIS);
    ctx->delta_min_fixed = rt_time_fixed_from_millis(RT_TIME_DEFAULT_MIN_DELTA_MILLIS);
    ctx->delta_max_fixed = rt_time_fixed_from_millis(RT_TIME_DEFAULT_MAX_DELTA_MILLIS);
    ctx->target_step_fixed = rt_ticks_to_fixed(1u, RT_TIME_DEFAULT_TARGET_STEP_HZ);
    ctx->max_updates_per_frame = RT_TIME_DEFAULT_MAX_UPDATES_PER_FRAME;
    ctx->regression_policy = RT_TIME_REGRESSION_HOLD;
    ctx->clamp_enabled = 1u;
    ctx->clamp_min_enabled = 0u;
    ctx->clamp_max_enabled = 1u;
    ctx->paused = 0u;
}

static void rt_time_context_zero(rt_time_context* ctx)
{
    if (!ctx) return;
    memset(ctx, 0, sizeof(*ctx));
    rt_time_apply_default_config(ctx);
    ctx->last_status = RT_TIME_ERR_NOT_INITIALIZED;
}

static void rt_time_reset_state(rt_time_context* ctx)
{
    if (!ctx) return;

    ctx->raw_now = (rt_time_fixed)0;
    ctx->raw_delta = (rt_time_fixed)0;
    ctx->now = (rt_time_fixed)0;
    ctx->delta = (rt_time_fixed)0;
    ctx->frame_count = 0u;
    ctx->clock_backsteps = 0u;
    ctx->num_clamped_updates = 0u;
    ctx->status_flags = 0u;
    ctx->last_step_flags = 0u;

    ctx->host_time = (rt_time_fixed)0;
    ctx->host_delta = (rt_time_fixed)0;
    ctx->sim_time = (rt_time_fixed)0;
    ctx->clamped_delta = (rt_time_fixed)0;
    ctx->scheduled_delta = (rt_time_fixed)0;
    ctx->accumulator = (rt_time_fixed)0;
    ctx->residual_time = (rt_time_fixed)0;
    ctx->sleep_hint = (rt_time_fixed)0;
    ctx->frame_index = 0u;
    ctx->num_max_update_hits = 0u;
    ctx->num_sleep_skipped = 0u;
    ctx->dropped_sim_steps = 0u;
    ctx->updates_to_run = 0u;
    ctx->should_sleep = 0u;

    memset(&ctx->last_step_result, 0, sizeof(ctx->last_step_result));
    ctx->initialized = 1u;
    ctx->last_status = RT_TIME_OK;
}

static void rt_time_apply_config(rt_time_context* ctx, const rt_time_config* cfg)
{
    if (!ctx || !cfg) return;

    ctx->scale_fixed = cfg->scale_fixed;
    ctx->max_step_fixed = cfg->max_step_fixed;
    ctx->delta_min_fixed = cfg->delta_min_fixed;
    ctx->delta_max_fixed = cfg->delta_max_fixed;
    ctx->target_step_fixed = cfg->target_step_fixed;
    ctx->max_updates_per_frame = cfg->max_updates_per_frame;
    ctx->regression_policy = cfg->regression_policy;
    ctx->paused = cfg->paused;
    ctx->clamp_enabled = cfg->clamp_enabled;
    ctx->clamp_min_enabled = cfg->clamp_min_enabled;
    ctx->clamp_max_enabled = cfg->clamp_max_enabled;

    if (ctx->delta_max_fixed == (rt_time_fixed)0 && ctx->max_step_fixed != (rt_time_fixed)0) {
        ctx->delta_max_fixed = ctx->max_step_fixed;
    }
    if (ctx->max_step_fixed == (rt_time_fixed)0 && ctx->delta_max_fixed != (rt_time_fixed)0) {
        ctx->max_step_fixed = ctx->delta_max_fixed;
    }
    if (ctx->target_step_fixed == (rt_time_fixed)0) {
        ctx->target_step_fixed = rt_ticks_to_fixed(1u, RT_TIME_DEFAULT_TARGET_STEP_HZ);
    }
    if (ctx->max_updates_per_frame == 0u) {
        ctx->max_updates_per_frame = RT_TIME_DEFAULT_MAX_UPDATES_PER_FRAME;
    }
}

static void rt_time_set_runtime_step_fields(rt_time_step_result* step,
                                            rt_time_context* ctx,
                                            rt_u32 flags,
                                            rt_time_fixed raw_delta,
                                            rt_time_fixed clamped_delta,
                                            rt_time_fixed compat_delta,
                                            rt_time_fixed scheduled_delta,
                                            rt_time_fixed residual_time,
                                            rt_time_fixed sleep_hint,
                                            rt_u32 updates_to_run)
{
    if (!step || !ctx) return;

    step->sim_real_delta_fixed = compat_delta;
    step->flags = flags;
    step->anomaly_flags = flags;

    step->host_time = ctx->host_time;
    step->sim_time = ctx->sim_time;
    step->raw_delta = raw_delta;
    step->clamped_delta = clamped_delta;
    step->scheduled_delta = scheduled_delta;
    step->accumulator = ctx->accumulator;
    step->residual_time = residual_time;
    step->target_step = ctx->target_step_fixed;
    step->sleep_hint = sleep_hint;
    step->updates_to_run = updates_to_run;
    step->max_updates_per_frame = ctx->max_updates_per_frame;
    step->frame_index = ctx->frame_index;
    step->frame_advance = 1u;

    step->pacing_result.should_sleep = ctx->should_sleep;
    step->pacing_result.under_run = (flags & RT_TIME_STATUS_UNDER_RUN) ? 1u : 0u;
    step->pacing_result.over_run = (flags & RT_TIME_STATUS_OVER_RUN) ? 1u : 0u;
    step->pacing_result.catch_up = (flags & RT_TIME_STATUS_CATCH_UP) ? 1u : 0u;
    step->pacing_result.over_budget =
        (flags & (RT_TIME_STATUS_EXCESSIVE_DELTA | RT_TIME_STATUS_MAX_UPDATES_HIT)) ? 1u : 0u;
    step->pacing_result.sleep_hint_fixed = sleep_hint;
}

static rt_time_status rt_time_apply_runtime_step(rt_time_context* ctx,
                                                 const rt_time_step_result* runtime_step,
                                                 rt_time_step_result* out_result)
{
    rt_time_step_result step;
    rt_time_fixed raw_delta;
    rt_time_fixed clamped_delta;
    rt_time_fixed compat_delta;
    rt_time_fixed scheduled_delta;
    rt_time_fixed residual_time;
    rt_time_fixed sleep_hint;
    rt_u64 full_updates;
    rt_u64 dropped_updates;
    rt_u64 max_updates;
    rt_u32 updates_to_run;
    rt_u32 flags;
    rt_u32 overflow;

    if (!ctx || !runtime_step) return RT_TIME_ERR_NULL_CONTEXT;

    step = *runtime_step;
    raw_delta = step.raw_real_delta_fixed;
    clamped_delta = raw_delta;
    compat_delta = raw_delta;
    scheduled_delta = (rt_time_fixed)0;
    residual_time = (rt_time_fixed)0;
    sleep_hint = (rt_time_fixed)0;
    full_updates = 0u;
    dropped_updates = 0u;
    updates_to_run = 0u;
    flags = step.flags;
    overflow = 0u;

    ctx->host_delta = raw_delta;
    ctx->host_time = step.real_total_fixed;
    ctx->raw_delta = raw_delta;
    ctx->raw_now = step.real_total_fixed;
    ctx->clock_backsteps = ctx->runtime.core.num_regressions;

    if (ctx->clamp_enabled) {
        if (ctx->clamp_min_enabled && raw_delta != (rt_time_fixed)0) {
            if (clamped_delta < ctx->delta_min_fixed) {
                clamped_delta = ctx->delta_min_fixed;
                flags |= RT_TIME_STATUS_CLAMPED | RT_TIME_STATUS_MIN_CLAMPED;
                ctx->num_clamped_updates = rt_time_add_u64_sat(ctx->num_clamped_updates,
                                                               1u,
                                                               &overflow);
            }
        }
        if (ctx->clamp_max_enabled && ctx->delta_max_fixed != (rt_time_fixed)0) {
            if (clamped_delta > ctx->delta_max_fixed) {
                clamped_delta = ctx->delta_max_fixed;
                flags |= RT_TIME_STATUS_CLAMPED |
                         RT_TIME_STATUS_MAX_CLAMPED |
                         RT_TIME_STATUS_EXCESSIVE_DELTA;
                ctx->num_clamped_updates = rt_time_add_u64_sat(ctx->num_clamped_updates,
                                                               1u,
                                                               &overflow);
            }
        }
    }

    compat_delta = clamped_delta;
    if (ctx->paused) {
        compat_delta = (rt_time_fixed)0;
        flags |= RT_TIME_STATUS_PAUSED_STEP;
    } else if (ctx->scale_fixed != RT_TIME_FIXED_ONE) {
        compat_delta = rt_time_fixed_mul(clamped_delta, ctx->scale_fixed, &overflow);
    }

    ctx->clamped_delta = clamped_delta;
    ctx->delta = compat_delta;
    ctx->now = rt_time_add_fixed_sat(ctx->now, compat_delta, &overflow);

    if (ctx->target_step_fixed != (rt_time_fixed)0) {
        ctx->accumulator = rt_time_add_fixed_sat(ctx->accumulator, compat_delta, &overflow);
        full_updates = ((rt_u64)ctx->accumulator) / ((rt_u64)ctx->target_step_fixed);
        residual_time = (rt_time_fixed)(((rt_u64)ctx->accumulator) %
                        ((rt_u64)ctx->target_step_fixed));

        max_updates = (ctx->max_updates_per_frame != 0u)
                    ? (rt_u64)ctx->max_updates_per_frame
                    : (rt_u64)RT_TIME_U32_MAX;

        if (full_updates > max_updates) {
            dropped_updates = full_updates - max_updates;
            full_updates = max_updates;
            flags |= RT_TIME_STATUS_MAX_UPDATES_HIT |
                     RT_TIME_STATUS_OVER_RUN |
                     RT_TIME_STATUS_CATCH_UP;
            ctx->num_max_update_hits = rt_time_add_u64_sat(ctx->num_max_update_hits,
                                                           1u,
                                                           &overflow);
            ctx->dropped_sim_steps = rt_time_add_u64_sat(ctx->dropped_sim_steps,
                                                         dropped_updates,
                                                         &overflow);
        } else if (full_updates > 1u) {
            flags |= RT_TIME_STATUS_OVER_RUN | RT_TIME_STATUS_CATCH_UP;
        } else if (full_updates == 0u) {
            flags |= RT_TIME_STATUS_UNDER_RUN;
        }

        if (compat_delta > ctx->target_step_fixed) {
            flags |= RT_TIME_STATUS_EXCESSIVE_DELTA;
        }

        updates_to_run = (full_updates >= (rt_u64)RT_TIME_U32_MAX)
                       ? RT_TIME_U32_MAX
                       : (rt_u32)full_updates;

        scheduled_delta = rt_time_scale_fixed_sat(ctx->target_step_fixed,
                                                  updates_to_run,
                                                  &overflow);
        ctx->accumulator = residual_time;
        ctx->residual_time = residual_time;
        ctx->sim_time = rt_time_add_fixed_sat(ctx->sim_time,
                                              scheduled_delta,
                                              &overflow);

        if (!ctx->paused && updates_to_run == 0u) {
            ctx->should_sleep = 1u;
            if (ctx->target_step_fixed > residual_time) {
                sleep_hint = ctx->target_step_fixed - residual_time;
            }
        } else {
            ctx->should_sleep = 0u;
            if (!ctx->paused &&
                ((flags & RT_TIME_STATUS_MAX_UPDATES_HIT) ||
                 (flags & RT_TIME_STATUS_CATCH_UP) ||
                 (flags & RT_TIME_STATUS_EXCESSIVE_DELTA))) {
                flags |= RT_TIME_STATUS_SLEEP_SKIPPED;
                ctx->num_sleep_skipped = rt_time_add_u64_sat(ctx->num_sleep_skipped,
                                                             1u,
                                                             &overflow);
            }
        }
    } else {
        scheduled_delta = compat_delta;
        ctx->sim_time = rt_time_add_fixed_sat(ctx->sim_time, scheduled_delta, &overflow);
        ctx->accumulator = (rt_time_fixed)0;
        ctx->residual_time = (rt_time_fixed)0;
        ctx->should_sleep = 0u;
        residual_time = (rt_time_fixed)0;
        updates_to_run = (compat_delta != (rt_time_fixed)0) ? 1u : 0u;
    }

    ctx->scheduled_delta = scheduled_delta;
    ctx->sleep_hint = sleep_hint;
    ctx->updates_to_run = updates_to_run;
    ctx->frame_index = rt_time_add_u64_sat(ctx->frame_index, 1u, &overflow);
    ctx->frame_count = ctx->frame_index;

    if (overflow) {
        flags |= RT_TIME_STATUS_OVERFLOW;
    }

    rt_time_set_runtime_step_fields(&step,
                                    ctx,
                                    flags,
                                    raw_delta,
                                    clamped_delta,
                                    compat_delta,
                                    scheduled_delta,
                                    residual_time,
                                    sleep_hint,
                                    updates_to_run);

    ctx->status_flags |= flags;
    ctx->last_step_flags = flags;
    ctx->last_status = RT_TIME_OK;
    ctx->last_step_result = step;
    ctx->initialized = 1u;

    if (out_result) {
        *out_result = step;
    }
    return RT_TIME_OK;
}

void rt_time_source_manual_init(rt_time_source* src,
                                rt_time_manual_source* manual,
                                rt_u64 hz,
                                rt_u8 bits)
{
    if (!src || !manual) return;

    rt_clock_source_default(src);
    manual->counter = 0u;
    src->get_counter = rt_time_manual_counter_callback;
    src->counter_hz = hz;
    src->counter_bits = (bits == 0u) ? 64u : bits;
    src->user = manual;
}

void rt_time_source_manual_set(rt_time_source* src,
                               rt_time_manual_source* manual,
                               rt_u64 counter)
{
    rt_u64 mask;

    if (!manual) return;
    mask = RT_TIME_U64_MAX;
    if (src) {
        mask = rt_time_source_mask(src->counter_bits);
    }
    manual->counter = counter & mask;
}

void rt_time_source_manual_advance(rt_time_source* src,
                                   rt_time_manual_source* manual,
                                   rt_u64 delta)
{
    rt_u64 mask;

    if (!manual) return;

    if (!src || src->counter_bits >= 64u) {
        manual->counter += delta;
        return;
    }

    mask = rt_time_source_mask(src->counter_bits);
    manual->counter = (manual->counter + delta) & mask;
}

rt_time_status rt_time_sample(const rt_time_source* src,
                              rt_time_sample_result* out_sample)
{
    if (!src) return RT_TIME_ERR_NULL_SOURCE;
    if (!src->get_counter) return RT_TIME_ERR_NULL_CALLBACK;
    if (src->counter_hz == (rt_u64)0) return RT_TIME_ERR_BAD_FREQUENCY;
    if (src->counter_bits == 0u || src->counter_bits > 64u) return RT_TIME_ERR_BAD_COUNTER_BITS;

    if (out_sample) {
        out_sample->counter = src->get_counter(src->user) & rt_time_source_mask(src->counter_bits);
        out_sample->flags = 0u;
    }
    return RT_TIME_OK;
}

void rt_time_config_default(rt_time_config* cfg)
{
    if (!cfg) return;

    cfg->scale_fixed = RT_TIME_FIXED_ONE;
    cfg->max_step_fixed = rt_time_fixed_from_millis(RT_TIME_DEFAULT_MAX_DELTA_MILLIS);
    cfg->delta_min_fixed = rt_time_fixed_from_millis(RT_TIME_DEFAULT_MIN_DELTA_MILLIS);
    cfg->delta_max_fixed = rt_time_fixed_from_millis(RT_TIME_DEFAULT_MAX_DELTA_MILLIS);
    cfg->target_step_fixed = rt_ticks_to_fixed(1u, RT_TIME_DEFAULT_TARGET_STEP_HZ);
    cfg->max_updates_per_frame = RT_TIME_DEFAULT_MAX_UPDATES_PER_FRAME;
    cfg->tick_hz = 0u;
    cfg->frame_hz = 0u;
    cfg->tick_rounding = RT_TIME_ROUND_EXACT_ACCUMULATE;
    cfg->frame_rounding = RT_TIME_ROUND_EXACT_ACCUMULATE;
    cfg->regression_policy = RT_TIME_REGRESSION_HOLD;
    cfg->paused = 0u;
    cfg->clamp_enabled = 1u;
    cfg->clamp_min_enabled = 0u;
    cfg->clamp_max_enabled = 1u;
}

rt_time_status rt_time_init_ex(rt_time_context* ctx,
                               const rt_time_source* src,
                               const rt_time_config* cfg)
{
    rt_clock_runtime_config runtime_cfg;
    rt_time_config local_cfg;
    rt_time_source local_src;
    rt_time_status status;

    if (!ctx) return RT_TIME_ERR_NULL_CONTEXT;

    rt_time_context_zero(ctx);
    if (cfg) {
        local_cfg = *cfg;
    } else {
        rt_time_config_default(&local_cfg);
    }

    rt_clock_runtime_config_default(&runtime_cfg);
    runtime_cfg.tick_hz = local_cfg.tick_hz;
    runtime_cfg.frame_hz = local_cfg.frame_hz;
    runtime_cfg.tick_rounding = local_cfg.tick_rounding;
    runtime_cfg.frame_rounding = local_cfg.frame_rounding;

    if (!src) {
        ctx->status_flags |= RT_TIME_STATUS_BAD_CONFIG;
        ctx->last_status = RT_TIME_ERR_NULL_SOURCE;
        return ctx->last_status;
    }

    local_src = *src;
    local_src.regression_policy = (rt_u8)local_cfg.regression_policy;

    status = rt_clock_runtime_init(&ctx->runtime, &local_src, &runtime_cfg);
    if (status != RT_TIME_OK) {
        ctx->status_flags |= RT_TIME_STATUS_BAD_CONFIG;
        ctx->last_status = status;
        return status;
    }

    rt_time_apply_config(ctx, &local_cfg);
    rt_time_reset_state(ctx);
    return RT_TIME_OK;
}

void rt_time_init(rt_time_context* ctx, const rt_time_source* src)
{
    (void)rt_time_init_ex(ctx, src, (const rt_time_config*)0);
}

rt_time_status rt_time_bind_source(rt_time_context* ctx, const rt_time_source* src)
{
    rt_clock_runtime_config runtime_cfg;
    rt_time_source local_src;
    rt_time_status status;

    if (!ctx) return RT_TIME_ERR_NULL_CONTEXT;
    if (!src) {
        ctx->last_status = RT_TIME_ERR_NULL_SOURCE;
        return ctx->last_status;
    }

    rt_clock_runtime_config_default(&runtime_cfg);
    runtime_cfg.tick_hz = ctx->runtime.tick.hz;
    runtime_cfg.frame_hz = ctx->runtime.frame.hz;
    runtime_cfg.tick_rounding = ctx->runtime.tick.rounding;
    runtime_cfg.frame_rounding = ctx->runtime.frame.rounding;

    local_src = *src;
    local_src.regression_policy = (rt_u8)ctx->regression_policy;

    status = rt_clock_runtime_init(&ctx->runtime, &local_src, &runtime_cfg);
    if (status != RT_TIME_OK) {
        ctx->status_flags |= RT_TIME_STATUS_BAD_CONFIG;
        ctx->last_status = status;
        ctx->initialized = 0u;
        return status;
    }

    rt_time_reset_state(ctx);
    return RT_TIME_OK;
}

void rt_time_reset(rt_time_context* ctx)
{
    if (!ctx) return;
    if (rt_clock_runtime_reset(&ctx->runtime) != RT_TIME_OK) {
        ctx->initialized = 0u;
        ctx->last_status = RT_TIME_ERR_NOT_INITIALIZED;
        return;
    }

    rt_time_reset_state(ctx);
}

rt_time_status rt_time_step(rt_time_context* ctx, rt_time_step_result* out_result)
{
    rt_time_step_result runtime_step;
    rt_time_status status;

    if (!ctx) return RT_TIME_ERR_NULL_CONTEXT;

    status = rt_clock_runtime_step(&ctx->runtime, &runtime_step);
    if (status != RT_TIME_OK) {
        ctx->last_status = ctx->runtime.last_status;
        return status;
    }
    return rt_time_apply_runtime_step(ctx, &runtime_step, out_result);
}

void rt_time_update(rt_time_context* ctx)
{
    (void)rt_time_step(ctx, (rt_time_step_result*)0);
}

rt_time_status rt_time_step_counter(rt_time_context* ctx,
                                    rt_u64 counter_sample,
                                    rt_time_step_result* out_result)
{
    rt_time_step_result runtime_step;
    rt_time_status status;

    if (!ctx) return RT_TIME_ERR_NULL_CONTEXT;
    status = rt_clock_runtime_step_counter(&ctx->runtime, counter_sample, &runtime_step);
    if (status != RT_TIME_OK) {
        ctx->last_status = status;
        return status;
    }
    return rt_time_apply_runtime_step(ctx, &runtime_step, out_result);
}

rt_time_status rt_time_step_delta(rt_time_context* ctx,
                                  rt_u64 counter_delta,
                                  rt_time_step_result* out_result)
{
    rt_time_step_result runtime_step;
    rt_time_status status;

    if (!ctx) return RT_TIME_ERR_NULL_CONTEXT;
    status = rt_clock_runtime_step_delta(&ctx->runtime, counter_delta, &runtime_step);
    if (status != RT_TIME_OK) {
        ctx->last_status = status;
        return status;
    }
    return rt_time_apply_runtime_step(ctx, &runtime_step, out_result);
}

void rt_time_pause_sim(rt_time_context* ctx)
{
    rt_time_set_paused(ctx, 1);
}

void rt_time_resume_sim(rt_time_context* ctx)
{
    rt_time_set_paused(ctx, 0);
}

void rt_time_set_paused(rt_time_context* ctx, int paused)
{
    if (!ctx) return;
    ctx->paused = (paused != 0) ? 1u : 0u;
    ctx->last_status = RT_TIME_OK;
}

void rt_time_toggle_paused(rt_time_context* ctx)
{
    if (!ctx) return;
    ctx->paused = ctx->paused ? 0u : 1u;
    ctx->last_status = RT_TIME_OK;
}

void rt_time_set_scale(rt_time_context* ctx, rt_time_fixed scale_fixed)
{
    if (!ctx) return;
    ctx->scale_fixed = scale_fixed;
    ctx->last_status = RT_TIME_OK;
}

void rt_time_set_scale_ratio(rt_time_context* ctx, rt_u32 numerator, rt_u32 denominator)
{
    if (!ctx) return;
    if (denominator == 0u) {
        ctx->scale_fixed = (rt_time_fixed)0;
    } else {
        ctx->scale_fixed = rt_ticks_to_fixed((rt_u64)numerator, (rt_u64)denominator);
    }
    ctx->last_status = RT_TIME_OK;
}

void rt_time_set_max_step(rt_time_context* ctx, rt_time_fixed max_step_fixed)
{
    if (!ctx) return;
    ctx->max_step_fixed = max_step_fixed;
    ctx->delta_max_fixed = max_step_fixed;
    ctx->clamp_enabled = (max_step_fixed != (rt_time_fixed)0) ? 1u : 0u;
    ctx->clamp_max_enabled = (max_step_fixed != (rt_time_fixed)0) ? 1u : 0u;
    ctx->last_status = RT_TIME_OK;
}

void rt_time_set_delta_clamp(rt_time_context* ctx,
                             rt_time_fixed min_delta_fixed,
                             rt_time_fixed max_delta_fixed)
{
    if (!ctx) return;
    ctx->delta_min_fixed = min_delta_fixed;
    ctx->delta_max_fixed = max_delta_fixed;
    ctx->max_step_fixed = max_delta_fixed;
    ctx->clamp_min_enabled = (min_delta_fixed != (rt_time_fixed)0) ? 1u : 0u;
    ctx->clamp_max_enabled = (max_delta_fixed != (rt_time_fixed)0) ? 1u : 0u;
    ctx->clamp_enabled = (ctx->clamp_min_enabled || ctx->clamp_max_enabled) ? 1u : 0u;
    ctx->last_status = RT_TIME_OK;
}

void rt_time_set_target_step(rt_time_context* ctx, rt_time_fixed target_step_fixed)
{
    if (!ctx) return;
    ctx->target_step_fixed = target_step_fixed;
    ctx->last_status = RT_TIME_OK;
}

void rt_time_set_target_hz(rt_time_context* ctx, rt_u32 hz)
{
    if (!ctx) return;
    if (hz == 0u) {
        ctx->target_step_fixed = (rt_time_fixed)0;
    } else {
        ctx->target_step_fixed = rt_ticks_to_fixed(1u, hz);
    }
    ctx->last_status = RT_TIME_OK;
}

void rt_time_set_max_updates_per_frame(rt_time_context* ctx, rt_u32 max_updates_per_frame)
{
    if (!ctx) return;
    ctx->max_updates_per_frame = (max_updates_per_frame == 0u)
                               ? RT_TIME_DEFAULT_MAX_UPDATES_PER_FRAME
                               : max_updates_per_frame;
    ctx->last_status = RT_TIME_OK;
}

void rt_time_set_clamp_enabled(rt_time_context* ctx, int enabled)
{
    if (!ctx) return;
    ctx->clamp_enabled = (enabled != 0) ? 1u : 0u;
    ctx->last_status = RT_TIME_OK;
}

void rt_time_clear_status_flags(rt_time_context* ctx, rt_u32 mask)
{
    if (!ctx) return;
    ctx->status_flags &= ~mask;
    rt_clock_runtime_clear_status_flags(&ctx->runtime, mask);
}

rt_time_fixed rt_time_get_host_time(const rt_time_context* ctx)
{
    return ctx ? ctx->host_time : (rt_time_fixed)0;
}

rt_time_fixed rt_time_get_host_delta(const rt_time_context* ctx)
{
    return ctx ? ctx->host_delta : (rt_time_fixed)0;
}

rt_time_fixed rt_time_get_sim_time(const rt_time_context* ctx)
{
    return ctx ? ctx->sim_time : (rt_time_fixed)0;
}

rt_time_fixed rt_time_get_residual_time(const rt_time_context* ctx)
{
    return ctx ? ctx->residual_time : (rt_time_fixed)0;
}

rt_time_fixed rt_time_get_target_step(const rt_time_context* ctx)
{
    return ctx ? ctx->target_step_fixed : (rt_time_fixed)0;
}

rt_u32 rt_time_get_updates_to_run(const rt_time_context* ctx)
{
    return ctx ? ctx->updates_to_run : 0u;
}

rt_u64 rt_time_get_frame(const rt_time_context* ctx)
{
    return ctx ? ctx->frame_index : (rt_u64)0;
}

rt_u32 rt_time_get_flags(const rt_time_context* ctx)
{
    return ctx ? ctx->status_flags : 0u;
}

rt_time_fixed rt_time_raw_now(const rt_time_context* ctx)
{
    return ctx ? ctx->raw_now : (rt_time_fixed)0;
}

rt_time_fixed rt_time_raw_delta(const rt_time_context* ctx)
{
    return ctx ? ctx->raw_delta : (rt_time_fixed)0;
}

rt_time_fixed rt_time_now(const rt_time_context* ctx)
{
    return ctx ? ctx->now : (rt_time_fixed)0;
}

rt_time_fixed rt_time_delta(const rt_time_context* ctx)
{
    return ctx ? ctx->delta : (rt_time_fixed)0;
}

rt_u64 rt_time_frame_count(const rt_time_context* ctx)
{
    return ctx ? ctx->frame_count : (rt_u64)0;
}

rt_u64 rt_time_clock_backsteps(const rt_time_context* ctx)
{
    return ctx ? ctx->clock_backsteps : (rt_u64)0;
}

rt_u64 rt_time_machine_total_ticks(const rt_time_context* ctx)
{
    return ctx ? ctx->runtime.core.machine_total_ticks : (rt_u64)0;
}

rt_u64 rt_time_tick_total(const rt_time_context* ctx)
{
    return ctx ? ctx->runtime.tick.total : (rt_u64)0;
}

rt_u64 rt_time_frame_total(const rt_time_context* ctx)
{
    return ctx ? ctx->runtime.frame.total : (rt_u64)0;
}

rt_time_phase rt_time_tick_phase_q0_32(const rt_time_context* ctx)
{
    return ctx ? ctx->runtime.tick.phase_q0_32 : (rt_time_phase)0;
}

rt_time_phase rt_time_frame_phase_q0_32(const rt_time_context* ctx)
{
    return ctx ? ctx->runtime.frame.phase_q0_32 : (rt_time_phase)0;
}

rt_u64 rt_time_num_wraps(const rt_time_context* ctx)
{
    return ctx ? ctx->runtime.core.num_wraps : (rt_u64)0;
}

rt_u64 rt_time_num_regressions(const rt_time_context* ctx)
{
    return ctx ? ctx->runtime.core.num_regressions : (rt_u64)0;
}

rt_u64 rt_time_num_clamped_updates(const rt_time_context* ctx)
{
    return ctx ? ctx->num_clamped_updates : (rt_u64)0;
}

rt_u64 rt_time_num_max_update_hits(const rt_time_context* ctx)
{
    return ctx ? ctx->num_max_update_hits : (rt_u64)0;
}

rt_u64 rt_time_dropped_sim_steps(const rt_time_context* ctx)
{
    return ctx ? ctx->dropped_sim_steps : (rt_u64)0;
}

rt_time_fixed rt_time_drift_estimate_fixed(const rt_time_context* ctx)
{
    return ctx ? ctx->runtime.drift_estimate_fixed : (rt_time_fixed)0;
}

int rt_time_is_paused(const rt_time_context* ctx)
{
    return ctx ? (ctx->paused != 0u) : 0;
}

int rt_time_is_valid(const rt_time_context* ctx)
{
    return ctx ? (ctx->initialized != 0u) : 0;
}

rt_time_status rt_time_last_status(const rt_time_context* ctx)
{
    return ctx ? ctx->last_status : RT_TIME_ERR_NULL_CONTEXT;
}

rt_u32 rt_time_status_flags(const rt_time_context* ctx)
{
    return ctx ? ctx->status_flags : 0u;
}

const rt_time_step_result* rt_time_last_step_result(const rt_time_context* ctx)
{
    return ctx ? &ctx->last_step_result : (const rt_time_step_result*)0;
}

rt_time_fixed rt_time_ticks_to_fixed_time(const rt_time_context* ctx, rt_ticks ticks)
{
    if (!ctx) return (rt_time_fixed)0;
    return rt_ticks_to_fixed(ticks, ctx->runtime.core.src.counter_hz);
}

rt_ticks rt_time_fixed_time_to_ticks_floor(const rt_time_context* ctx, rt_time_fixed value)
{
    if (!ctx) return (rt_ticks)0;
    return rt_fixed_to_ticks_floor(value, ctx->runtime.core.src.counter_hz);
}

rt_ticks rt_time_fixed_time_to_ticks_ceil(const rt_time_context* ctx, rt_time_fixed value)
{
    if (!ctx) return (rt_ticks)0;
    return rt_fixed_to_ticks_ceil(value, ctx->runtime.core.src.counter_hz);
}

rt_ticks rt_time_fixed_time_to_ticks_nearest(const rt_time_context* ctx, rt_time_fixed value)
{
    if (!ctx) return (rt_ticks)0;
    return rt_fixed_to_ticks_nearest(value, ctx->runtime.core.src.counter_hz);
}

void rt_timer_set_domain(rt_timer* t, rt_time_domain domain)
{
    rt_timer_set_domain_fixed(t, domain);
}

void rt_timer_start(rt_timer* t, const rt_time_context* ctx,
                    rt_time_fixed duration_fixed, int looping)
{
    (void)ctx;
    rt_timer_start_fixed(t, duration_fixed, looping);
}

void rt_timer_start_millis_ctx(rt_timer* t, const rt_time_context* ctx,
                               rt_u32 millis, int looping)
{
    (void)ctx;
    rt_timer_start_millis(t, millis, looping);
}

int rt_timer_tick(rt_timer* t, const rt_time_context* ctx)
{
    rt_time_fixed delta_fixed;

    if (!t || !ctx) return 0;
    delta_fixed = (t->domain == (rt_u8)RT_TIME_DOMAIN_HOST)
                ? ctx->host_delta
                : ctx->scheduled_delta;
    return rt_timer_step_fixed(t, delta_fixed);
}

int rt_timer_tick_count(rt_timer* t, const rt_time_context* ctx)
{
    rt_time_fixed delta_fixed;

    if (!t || !ctx) return 0;
    delta_fixed = (t->domain == (rt_u8)RT_TIME_DOMAIN_HOST)
                ? ctx->host_delta
                : ctx->scheduled_delta;
    return rt_timer_step_count_fixed(t, delta_fixed);
}

int rt_timer_update(rt_timer* t, const rt_time_context* ctx)
{
    if (!ctx) return 0;
    return rt_timer_step_fixed(t, ctx->delta);
}

int rt_timer_update_count(rt_timer* t, const rt_time_context* ctx)
{
    if (!ctx) return 0;
    return rt_timer_step_count_fixed(t, ctx->delta);
}

int rt_timer_expired(const rt_timer* t)
{
    return rt_timer_expired_fixed(t);
}

void rt_timer_restart(rt_timer* t)
{
    rt_timer_restart_fixed(t);
}

rt_u64 rt_timer_total_fires(const rt_timer* t)
{
    return rt_timer_total_fires_fixed(t);
}

void rt_fixed_step_init(rt_fixed_step* fs,
                        rt_time_fixed step_fixed,
                        int max_steps_per_update)
{
    if (!fs) return;
    fs->step_fixed = step_fixed;
    fs->accumulator_fixed = (rt_time_fixed)0;
    fs->alpha_q0_32 = 0u;
    fs->max_steps_per_update = (max_steps_per_update > 0) ? max_steps_per_update : 0;
    fs->total_steps = 0u;
    fs->dropped_updates = 0u;
}

void rt_fixed_step_reset(rt_fixed_step* fs)
{
    if (!fs) return;
    fs->accumulator_fixed = (rt_time_fixed)0;
    fs->alpha_q0_32 = 0u;
    fs->total_steps = 0u;
    fs->dropped_updates = 0u;
}

int rt_fixed_step_update(rt_fixed_step* fs, const rt_time_context* ctx)
{
    rt_u32 overflow;
    rt_time_fixed max_accumulator;
    rt_u64 steps;

    if (!fs || !ctx) return 0;
    if (fs->step_fixed == (rt_time_fixed)0) return 0;

    overflow = 0u;
    fs->accumulator_fixed = rt_time_add_fixed_sat(fs->accumulator_fixed,
                                                  ctx->delta,
                                                  &overflow);

    if (fs->max_steps_per_update > 0) {
        max_accumulator = rt_time_scale_fixed_sat(fs->step_fixed,
                                                  (rt_u32)fs->max_steps_per_update,
                                                  &overflow);
        if (fs->accumulator_fixed > max_accumulator) {
            fs->accumulator_fixed = max_accumulator;
            fs->dropped_updates = rt_time_add_u64_sat(fs->dropped_updates, 1u, &overflow);
        }
    }

    steps = (rt_u64)fs->accumulator_fixed / (rt_u64)fs->step_fixed;
    fs->accumulator_fixed = (rt_time_fixed)(((rt_u64)fs->accumulator_fixed) % ((rt_u64)fs->step_fixed));
    fs->alpha_q0_32 = rt_time_phase_from_fraction((rt_u64)fs->accumulator_fixed,
                                                  (rt_u64)fs->step_fixed);
    fs->total_steps = rt_time_add_u64_sat(fs->total_steps, steps, &overflow);

    if (steps > 0x7FFFFFFFu) return 0x7FFFFFFF;
    return (int)steps;
}

rt_time_phase rt_fixed_step_alpha(const rt_fixed_step* fs)
{
    return fs ? fs->alpha_q0_32 : (rt_time_phase)0;
}

rt_u64 rt_fixed_step_total_steps(const rt_fixed_step* fs)
{
    return fs ? fs->total_steps : (rt_u64)0;
}

rt_u64 rt_fixed_step_dropped_updates(const rt_fixed_step* fs)
{
    return fs ? fs->dropped_updates : (rt_u64)0;
}
