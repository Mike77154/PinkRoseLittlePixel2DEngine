#include "rt_timers.h"

#include <limits.h>

void rt_timer_init(rt_timer* t)
{
    if (!t) return;
    t->remaining_fixed = (rt_time_fixed)0;
    t->period_fixed = (rt_time_fixed)0;
    t->total_fires = 0u;
    t->active = 0u;
    t->looping = 0u;
    t->pending = 0u;
    t->expired_latched = 0u;
    t->domain = (rt_u8)RT_TIME_DOMAIN_SIM;
}

void rt_timer_start_fixed(rt_timer* t, rt_time_fixed duration_fixed, int looping)
{
    rt_time_domain domain;

    if (!t) return;

    domain = (rt_time_domain)t->domain;
    rt_timer_init(t);
    t->domain = (rt_u8)domain;

    if (duration_fixed == (rt_time_fixed)0) {
        t->active = 1u;
        t->pending = 1u;
        t->looping = (looping != 0) ? 1u : 0u;
        return;
    }

    t->remaining_fixed = duration_fixed;
    t->period_fixed = duration_fixed;
    t->active = 1u;
    t->looping = (looping != 0) ? 1u : 0u;
}

void rt_timer_start_millis(rt_timer* t, rt_u32 millis, int looping)
{
    rt_timer_start_fixed(t, rt_time_fixed_from_millis(millis), looping);
}

void rt_timer_stop(rt_timer* t)
{
    rt_time_domain domain;
    rt_u64 total_fires;

    if (!t) return;
    domain = (rt_time_domain)t->domain;
    total_fires = t->total_fires;
    rt_timer_init(t);
    t->domain = (rt_u8)domain;
    t->total_fires = total_fires;
}

void rt_timer_set_domain_fixed(rt_timer* t, rt_time_domain domain)
{
    if (!t) return;
    t->domain = (rt_u8)domain;
}

void rt_timer_restart_fixed(rt_timer* t)
{
    if (!t) return;
    t->expired_latched = 0u;
    if (t->period_fixed == (rt_time_fixed)0) {
        t->active = 1u;
        t->pending = 1u;
        t->remaining_fixed = (rt_time_fixed)0;
        return;
    }
    t->remaining_fixed = t->period_fixed;
    t->active = 1u;
    t->pending = 0u;
}

static int rt_timer_saturate_count(rt_u64 value)
{
    if (value >= (rt_u64)INT_MAX) return INT_MAX;
    return (int)value;
}

int rt_timer_step_count_fixed(rt_timer* t, rt_time_fixed delta_fixed)
{
    rt_u64 fires;
    rt_time_fixed overshoot;
    rt_time_fixed remainder;
    rt_u64 local_fires;

    if (!t) return 0;
    if (!t->active) {
        t->expired_latched = 0u;
        return 0;
    }

    t->expired_latched = 0u;

    if (t->pending) {
        t->pending = 0u;
        t->expired_latched = 1u;
        local_fires = 1u;
        t->total_fires += local_fires;
        if (t->looping && t->period_fixed != (rt_time_fixed)0) {
            t->remaining_fixed = t->period_fixed;
            t->active = 1u;
        } else {
            t->active = 0u;
            t->remaining_fixed = (rt_time_fixed)0;
            t->period_fixed = t->looping ? t->period_fixed : (rt_time_fixed)0;
        }
        return 1;
    }

    if (delta_fixed == (rt_time_fixed)0) return 0;

    if (delta_fixed < t->remaining_fixed) {
        t->remaining_fixed -= delta_fixed;
        return 0;
    }

    if (!t->looping || t->period_fixed == (rt_time_fixed)0) {
        t->active = 0u;
        t->remaining_fixed = (rt_time_fixed)0;
        t->expired_latched = 1u;
        t->total_fires += 1u;
        return 1;
    }

    overshoot = delta_fixed - t->remaining_fixed;
    fires = 1u + rt_time_fixed_divmod(overshoot, t->period_fixed, &remainder);

    if (remainder == (rt_time_fixed)0) {
        t->remaining_fixed = t->period_fixed;
    } else {
        t->remaining_fixed = t->period_fixed - remainder;
    }

    t->active = 1u;
    t->expired_latched = (fires != 0u) ? 1u : 0u;
    t->total_fires += fires;
    return rt_timer_saturate_count(fires);
}

int rt_timer_step_fixed(rt_timer* t, rt_time_fixed delta_fixed)
{
    return rt_timer_step_count_fixed(t, delta_fixed) > 0;
}

int rt_timer_expired_fixed(const rt_timer* t)
{
    return t ? (t->expired_latched != 0u) : 0;
}

rt_u64 rt_timer_total_fires_fixed(const rt_timer* t)
{
    return t ? t->total_fires : (rt_u64)0;
}

rt_time_fixed rt_timer_remaining(const rt_timer* t)
{
    return t ? t->remaining_fixed : (rt_time_fixed)0;
}

int rt_timer_is_active(const rt_timer* t)
{
    return t ? (t->active != 0u) : 0;
}
