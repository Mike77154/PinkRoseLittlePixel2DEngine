#ifndef RT_TIMERS_H
#define RT_TIMERS_H

#include "rt_time_base.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct rt_timer {
    rt_time_fixed remaining_fixed;
    rt_time_fixed period_fixed;
    rt_u64        total_fires;
    rt_u8         active;
    rt_u8         looping;
    rt_u8         pending;
    rt_u8         expired_latched;
    rt_u8         domain;
} rt_timer;

void          rt_timer_init(rt_timer* t);
void          rt_timer_start_fixed(rt_timer* t, rt_time_fixed duration_fixed, int looping);
void          rt_timer_start_millis(rt_timer* t, rt_u32 millis, int looping);
void          rt_timer_stop(rt_timer* t);
void          rt_timer_set_domain_fixed(rt_timer* t, rt_time_domain domain);
void          rt_timer_restart_fixed(rt_timer* t);
int           rt_timer_step_fixed(rt_timer* t, rt_time_fixed delta_fixed);
int           rt_timer_step_count_fixed(rt_timer* t, rt_time_fixed delta_fixed);
int           rt_timer_expired_fixed(const rt_timer* t);
rt_u64        rt_timer_total_fires_fixed(const rt_timer* t);
rt_time_fixed rt_timer_remaining(const rt_timer* t);
int           rt_timer_is_active(const rt_timer* t);

#ifdef __cplusplus
}
#endif

#endif
