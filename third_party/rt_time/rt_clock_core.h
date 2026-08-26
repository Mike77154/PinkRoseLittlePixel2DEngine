#ifndef RT_CLOCK_CORE_H
#define RT_CLOCK_CORE_H

#include "rt_time_base.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct rt_clock_source {
    rt_u64 (*get_counter)(void* user);
    rt_u64                     counter_hz;
    rt_u8                      counter_bits;
    rt_u8                      regression_policy;
    void*                      user;
} rt_clock_source;

typedef struct rt_clock_core {
    rt_clock_source         src;
    rt_u64                  start_counter;
    rt_u64                  last_counter;
    rt_u64                  counter_mask;
    rt_u64                  machine_total_ticks;
    rt_time_fixed           real_total_fixed;
    rt_time_fixed           last_real_delta_fixed;
    rt_u64                  last_raw_ticks_delta;
    rt_u64                  num_wraps;
    rt_u64                  num_regressions;
    rt_time_fixed           max_delta_seen;
    rt_u32                  status_flags;
    rt_u32                  last_step_flags;
    rt_u8                   initialized;
    rt_time_status          last_status;
} rt_clock_core;

void           rt_clock_source_default(rt_clock_source* src);
rt_time_status rt_clock_core_init(rt_clock_core* core, const rt_clock_source* src);
rt_time_status rt_clock_core_reset(rt_clock_core* core);
rt_time_status rt_clock_core_step(rt_clock_core* core, rt_time_step_result* out_result);
rt_time_status rt_clock_core_step_counter(rt_clock_core* core,
                                          rt_u64 counter_sample,
                                          rt_time_step_result* out_result);
rt_time_status rt_clock_core_step_delta(rt_clock_core* core,
                                        rt_u64 counter_delta,
                                        rt_time_step_result* out_result);
void           rt_clock_core_clear_status_flags(rt_clock_core* core, rt_u32 mask);
int            rt_clock_core_is_valid(const rt_clock_core* core);

rt_u64         rt_clock_core_machine_total_ticks(const rt_clock_core* core);
rt_time_fixed  rt_clock_core_real_total_fixed(const rt_clock_core* core);
rt_time_fixed  rt_clock_core_last_real_delta_fixed(const rt_clock_core* core);
rt_u64         rt_clock_core_last_raw_ticks_delta(const rt_clock_core* core);
rt_u64         rt_clock_core_num_wraps(const rt_clock_core* core);
rt_u64         rt_clock_core_num_regressions(const rt_clock_core* core);
rt_time_fixed  rt_clock_core_max_delta_seen(const rt_clock_core* core);
rt_u32         rt_clock_core_status_flags(const rt_clock_core* core);
rt_time_status rt_clock_core_last_status(const rt_clock_core* core);

#ifdef __cplusplus
}
#endif

#endif
