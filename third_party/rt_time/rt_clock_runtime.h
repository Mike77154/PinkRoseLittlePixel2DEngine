#ifndef RT_CLOCK_RUNTIME_H
#define RT_CLOCK_RUNTIME_H

#include "rt_clock_core.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct rt_clock_runtime_config {
    rt_u32                 tick_hz;
    rt_u32                 frame_hz;
    rt_time_rounding_mode  tick_rounding;
    rt_time_rounding_mode  frame_rounding;
} rt_clock_runtime_config;

typedef struct rt_clock_channel {
    rt_u32                hz;
    rt_time_rounding_mode rounding;
    rt_u64                total;
    rt_u64                residual;
    rt_time_phase         phase_q0_32;
} rt_clock_channel;

typedef struct rt_clock_runtime {
    rt_clock_core     core;
    rt_clock_channel  tick;
    rt_clock_channel  frame;
    rt_u64            update_total;
    rt_u64            last_raw_ticks_delta;
    rt_u64            last_ticks_advanced;
    rt_u64            last_frames_advanced;
    rt_time_fixed     last_raw_real_delta_fixed;
    rt_time_fixed     drift_estimate_fixed;
    rt_u32            status_flags;
    rt_u32            last_step_flags;
    rt_time_status    last_status;
    rt_u8             initialized;
} rt_clock_runtime;

void           rt_clock_runtime_config_default(rt_clock_runtime_config* cfg);
rt_time_status rt_clock_runtime_init(rt_clock_runtime* runtime,
                                     const rt_clock_source* src,
                                     const rt_clock_runtime_config* cfg);
rt_time_status rt_clock_runtime_reset(rt_clock_runtime* runtime);
rt_time_status rt_clock_runtime_step(rt_clock_runtime* runtime,
                                     rt_time_step_result* out_result);
rt_time_status rt_clock_runtime_step_counter(rt_clock_runtime* runtime,
                                             rt_u64 counter_sample,
                                             rt_time_step_result* out_result);
rt_time_status rt_clock_runtime_step_delta(rt_clock_runtime* runtime,
                                           rt_u64 counter_delta,
                                           rt_time_step_result* out_result);
void           rt_clock_runtime_clear_status_flags(rt_clock_runtime* runtime, rt_u32 mask);
int            rt_clock_runtime_is_valid(const rt_clock_runtime* runtime);

rt_u64         rt_clock_runtime_tick_total(const rt_clock_runtime* runtime);
rt_u64         rt_clock_runtime_frame_total(const rt_clock_runtime* runtime);
rt_time_phase  rt_clock_runtime_tick_phase_q0_32(const rt_clock_runtime* runtime);
rt_time_phase  rt_clock_runtime_frame_phase_q0_32(const rt_clock_runtime* runtime);
rt_u64         rt_clock_runtime_update_total(const rt_clock_runtime* runtime);
rt_u64         rt_clock_runtime_last_ticks_advanced(const rt_clock_runtime* runtime);
rt_u64         rt_clock_runtime_last_frames_advanced(const rt_clock_runtime* runtime);
rt_time_fixed  rt_clock_runtime_last_raw_real_delta_fixed(const rt_clock_runtime* runtime);
rt_time_fixed  rt_clock_runtime_drift_estimate_fixed(const rt_clock_runtime* runtime);
rt_u32         rt_clock_runtime_status_flags(const rt_clock_runtime* runtime);
rt_time_status rt_clock_runtime_last_status(const rt_clock_runtime* runtime);

#ifdef __cplusplus
}
#endif

#endif
