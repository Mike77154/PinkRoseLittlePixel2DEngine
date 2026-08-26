#ifndef RT_TIME_H
#define RT_TIME_H

#include "rt_time_config.h"
#include "rt_time_base.h"
#include "rt_clock_core.h"
#include "rt_clock_runtime.h"
#include "rt_timers.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef rt_clock_source rt_time_source;

typedef struct rt_time_manual_source {
    rt_u64 counter;
} rt_time_manual_source;

typedef struct rt_time_sample_result {
    rt_u64 counter;
    rt_u32 flags;
} rt_time_sample_result;

typedef struct rt_time_config {
    rt_time_fixed            scale_fixed;
    rt_time_fixed            max_step_fixed;
    rt_time_fixed            delta_min_fixed;
    rt_time_fixed            delta_max_fixed;
    rt_time_fixed            target_step_fixed;
    rt_u32                   max_updates_per_frame;
    rt_u32                   tick_hz;
    rt_u32                   frame_hz;
    rt_time_rounding_mode    tick_rounding;
    rt_time_rounding_mode    frame_rounding;
    rt_time_regression_policy regression_policy;
    rt_u8                    paused;
    rt_u8                    clamp_enabled;
    rt_u8                    clamp_min_enabled;
    rt_u8                    clamp_max_enabled;
} rt_time_config;

typedef struct rt_time_context {
    rt_clock_runtime         runtime;
    rt_time_fixed            raw_now;
    rt_time_fixed            raw_delta;
    rt_time_fixed            now;
    rt_time_fixed            delta;
    rt_time_fixed            scale_fixed;
    rt_time_fixed            max_step_fixed;
    rt_u64                   frame_count;
    rt_u64                   clock_backsteps;
    rt_u64                   num_clamped_updates;
    rt_u32                   status_flags;
    rt_u32                   last_step_flags;
    rt_time_status           last_status;
    rt_u8                    paused;
    rt_u8                    clamp_enabled;
    rt_u8                    initialized;
    rt_time_step_result      last_step_result;

    rt_time_fixed            host_time;
    rt_time_fixed            host_delta;
    rt_time_fixed            sim_time;
    rt_time_fixed            clamped_delta;
    rt_time_fixed            scheduled_delta;
    rt_time_fixed            delta_min_fixed;
    rt_time_fixed            delta_max_fixed;
    rt_time_fixed            target_step_fixed;
    rt_time_fixed            accumulator;
    rt_time_fixed            residual_time;
    rt_time_fixed            sleep_hint;
    rt_u64                   frame_index;
    rt_u64                   num_max_update_hits;
    rt_u64                   num_sleep_skipped;
    rt_u64                   dropped_sim_steps;
    rt_u32                   updates_to_run;
    rt_u32                   max_updates_per_frame;
    rt_time_regression_policy regression_policy;
    rt_u8                    clamp_min_enabled;
    rt_u8                    clamp_max_enabled;
    rt_u8                    should_sleep;
} rt_time_context;

typedef rt_time_config   rt_time_cfg;
typedef rt_time_context  rt_time_ctx;

typedef struct rt_fixed_step {
    rt_time_fixed step_fixed;
    rt_time_fixed accumulator_fixed;
    rt_time_phase alpha_q0_32;
    int           max_steps_per_update;
    rt_u64        total_steps;
    rt_u64        dropped_updates;
} rt_fixed_step;

void           rt_time_source_manual_init(rt_time_source* src,
                                          rt_time_manual_source* manual,
                                          rt_u64 hz,
                                          rt_u8 bits);
void           rt_time_source_manual_set(rt_time_source* src,
                                         rt_time_manual_source* manual,
                                         rt_u64 counter);
void           rt_time_source_manual_advance(rt_time_source* src,
                                             rt_time_manual_source* manual,
                                             rt_u64 delta);
rt_time_status rt_time_sample(const rt_time_source* src,
                              rt_time_sample_result* out_sample);

void           rt_time_config_default(rt_time_config* cfg);
rt_time_status rt_time_init_ex(rt_time_context* ctx,
                               const rt_time_source* src,
                               const rt_time_config* cfg);
void           rt_time_init(rt_time_context* ctx, const rt_time_source* src);
rt_time_status rt_time_bind_source(rt_time_context* ctx, const rt_time_source* src);
void           rt_time_reset(rt_time_context* ctx);
rt_time_status rt_time_step(rt_time_context* ctx, rt_time_step_result* out_result);
void           rt_time_update(rt_time_context* ctx);
rt_time_status rt_time_step_counter(rt_time_context* ctx,
                                    rt_u64 counter_sample,
                                    rt_time_step_result* out_result);
rt_time_status rt_time_step_delta(rt_time_context* ctx,
                                  rt_u64 counter_delta,
                                  rt_time_step_result* out_result);

void           rt_time_pause_sim(rt_time_context* ctx);
void           rt_time_resume_sim(rt_time_context* ctx);
void           rt_time_set_paused(rt_time_context* ctx, int paused);
void           rt_time_toggle_paused(rt_time_context* ctx);
void           rt_time_set_scale(rt_time_context* ctx, rt_time_fixed scale_fixed);
void           rt_time_set_scale_ratio(rt_time_context* ctx, rt_u32 numerator, rt_u32 denominator);
void           rt_time_set_max_step(rt_time_context* ctx, rt_time_fixed max_step_fixed);
void           rt_time_set_delta_clamp(rt_time_context* ctx,
                                       rt_time_fixed min_delta_fixed,
                                       rt_time_fixed max_delta_fixed);
void           rt_time_set_target_step(rt_time_context* ctx, rt_time_fixed target_step_fixed);
void           rt_time_set_target_hz(rt_time_context* ctx, rt_u32 hz);
void           rt_time_set_max_updates_per_frame(rt_time_context* ctx, rt_u32 max_updates_per_frame);
void           rt_time_set_clamp_enabled(rt_time_context* ctx, int enabled);
void           rt_time_clear_status_flags(rt_time_context* ctx, rt_u32 mask);

rt_time_fixed  rt_time_get_host_time(const rt_time_context* ctx);
rt_time_fixed  rt_time_get_host_delta(const rt_time_context* ctx);
rt_time_fixed  rt_time_get_sim_time(const rt_time_context* ctx);
rt_time_fixed  rt_time_get_residual_time(const rt_time_context* ctx);
rt_time_fixed  rt_time_get_target_step(const rt_time_context* ctx);
rt_u32         rt_time_get_updates_to_run(const rt_time_context* ctx);
rt_u64         rt_time_get_frame(const rt_time_context* ctx);
rt_u32         rt_time_get_flags(const rt_time_context* ctx);

rt_time_fixed  rt_time_raw_now(const rt_time_context* ctx);
rt_time_fixed  rt_time_raw_delta(const rt_time_context* ctx);
rt_time_fixed  rt_time_now(const rt_time_context* ctx);
rt_time_fixed  rt_time_delta(const rt_time_context* ctx);
rt_u64         rt_time_frame_count(const rt_time_context* ctx);
rt_u64         rt_time_clock_backsteps(const rt_time_context* ctx);
rt_u64         rt_time_machine_total_ticks(const rt_time_context* ctx);
rt_u64         rt_time_tick_total(const rt_time_context* ctx);
rt_u64         rt_time_frame_total(const rt_time_context* ctx);
rt_time_phase  rt_time_tick_phase_q0_32(const rt_time_context* ctx);
rt_time_phase  rt_time_frame_phase_q0_32(const rt_time_context* ctx);
rt_u64         rt_time_num_wraps(const rt_time_context* ctx);
rt_u64         rt_time_num_regressions(const rt_time_context* ctx);
rt_u64         rt_time_num_clamped_updates(const rt_time_context* ctx);
rt_u64         rt_time_num_max_update_hits(const rt_time_context* ctx);
rt_u64         rt_time_dropped_sim_steps(const rt_time_context* ctx);
rt_time_fixed  rt_time_drift_estimate_fixed(const rt_time_context* ctx);
int            rt_time_is_paused(const rt_time_context* ctx);
int            rt_time_is_valid(const rt_time_context* ctx);
rt_time_status rt_time_last_status(const rt_time_context* ctx);
rt_u32         rt_time_status_flags(const rt_time_context* ctx);
const rt_time_step_result* rt_time_last_step_result(const rt_time_context* ctx);

rt_time_fixed  rt_time_ticks_to_fixed_time(const rt_time_context* ctx, rt_ticks ticks);
rt_ticks       rt_time_fixed_time_to_ticks_floor(const rt_time_context* ctx, rt_time_fixed value);
rt_ticks       rt_time_fixed_time_to_ticks_ceil(const rt_time_context* ctx, rt_time_fixed value);
rt_ticks       rt_time_fixed_time_to_ticks_nearest(const rt_time_context* ctx, rt_time_fixed value);

void           rt_timer_set_domain(rt_timer* t, rt_time_domain domain);
void           rt_timer_start(rt_timer* t, const rt_time_context* ctx,
                              rt_time_fixed duration_fixed, int looping);
void           rt_timer_start_millis_ctx(rt_timer* t, const rt_time_context* ctx,
                                         rt_u32 millis, int looping);
int            rt_timer_tick(rt_timer* t, const rt_time_context* ctx);
int            rt_timer_tick_count(rt_timer* t, const rt_time_context* ctx);
int            rt_timer_update(rt_timer* t, const rt_time_context* ctx);
int            rt_timer_update_count(rt_timer* t, const rt_time_context* ctx);
int            rt_timer_expired(const rt_timer* t);
void           rt_timer_restart(rt_timer* t);
rt_u64         rt_timer_total_fires(const rt_timer* t);

void           rt_fixed_step_init(rt_fixed_step* fs,
                                  rt_time_fixed step_fixed,
                                  int max_steps_per_update);
void           rt_fixed_step_reset(rt_fixed_step* fs);
int            rt_fixed_step_update(rt_fixed_step* fs, const rt_time_context* ctx);
rt_time_phase  rt_fixed_step_alpha(const rt_fixed_step* fs);
rt_u64         rt_fixed_step_total_steps(const rt_fixed_step* fs);
rt_u64         rt_fixed_step_dropped_updates(const rt_fixed_step* fs);

#ifdef __cplusplus
}
#endif

#endif
