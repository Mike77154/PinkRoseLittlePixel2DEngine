#include "rt_time.h"

#include <assert.h>
#include <stdio.h>

typedef struct fake_clock {
    rt_u64 counter;
} fake_clock;

static rt_u64 fake_get_counter(void* user)
{
    fake_clock* clock_state;

    clock_state = (fake_clock*)user;
    return clock_state->counter;
}

static rt_u64 fixed_ms(rt_time_fixed value)
{
    return rt_time_fixed_to_millis(value);
}

static void make_source(rt_time_source* src,
                        fake_clock* clock_state,
                        rt_u64 hz,
                        rt_u8 bits)
{
    src->get_counter = fake_get_counter;
    src->counter_hz = hz;
    src->counter_bits = bits;
    src->regression_policy = (rt_u8)RT_TIME_REGRESSION_HOLD;
    src->user = clock_state;
}

static void test_compat_raw_pause_scale(void)
{
    fake_clock clock_state;
    rt_time_source src;
    rt_time_context ctx;

    clock_state.counter = 1000u;
    make_source(&src, &clock_state, 1000u, 64u);
    rt_time_init(&ctx, &src);
    assert(rt_time_is_valid(&ctx));

    clock_state.counter += 100u;
    rt_time_update(&ctx);
    assert(fixed_ms(rt_time_raw_delta(&ctx)) == 100u);
    assert(fixed_ms(rt_time_delta(&ctx)) == 100u);
    assert(fixed_ms(rt_time_raw_now(&ctx)) == 100u);
    assert(fixed_ms(rt_time_now(&ctx)) == 100u);

    rt_time_set_scale_ratio(&ctx, 1u, 2u);
    clock_state.counter += 100u;
    rt_time_update(&ctx);
    assert(fixed_ms(rt_time_raw_delta(&ctx)) == 100u);
    assert(fixed_ms(rt_time_delta(&ctx)) == 50u);
    assert(fixed_ms(rt_time_now(&ctx)) == 150u);

    rt_time_set_paused(&ctx, 1);
    clock_state.counter += 300u;
    rt_time_update(&ctx);
    assert(fixed_ms(rt_time_raw_delta(&ctx)) == 300u);
    assert(fixed_ms(rt_time_delta(&ctx)) == 0u);
    assert(fixed_ms(rt_time_raw_now(&ctx)) == 500u);
    assert(fixed_ms(rt_time_now(&ctx)) == 150u);
    assert((rt_time_status_flags(&ctx) & RT_TIME_STATUS_PAUSED_STEP) != 0u);
}

static void test_wrap_and_regression(void)
{
    fake_clock clock_state;
    rt_time_source src;
    rt_time_context ctx;
    rt_time_step_result step;

    clock_state.counter = 250u;
    make_source(&src, &clock_state, 1000u, 8u);
    rt_time_init(&ctx, &src);

    assert(rt_time_step_counter(&ctx, 5u, &step) == RT_TIME_OK);
    assert(step.raw_ticks_delta == 11u);
    assert((step.flags & RT_TIME_STATUS_WRAP) != 0u);
    assert(rt_time_num_wraps(&ctx) == 1u);

    clock_state.counter = 100u;
    make_source(&src, &clock_state, 1000u, 64u);
    rt_time_init(&ctx, &src);

    assert(rt_time_step_counter(&ctx, 90u, &step) == RT_TIME_OK);
    assert(step.raw_ticks_delta == 0u);
    assert((step.flags & RT_TIME_STATUS_REGRESSION) != 0u);
    assert(rt_time_num_regressions(&ctx) == 1u);
}

static void test_runtime_tick_frame_phase(void)
{
    fake_clock clock_state;
    rt_time_source src;
    rt_time_context ctx;
    rt_time_config cfg;
    rt_time_step_result step;

    clock_state.counter = 0u;
    make_source(&src, &clock_state, 1000u, 64u);

    rt_time_config_default(&cfg);
    cfg.tick_hz = 60u;
    cfg.frame_hz = 30u;
    cfg.max_step_fixed = (rt_time_fixed)0;
    cfg.delta_max_fixed = (rt_time_fixed)0;
    cfg.clamp_enabled = 0u;
    cfg.clamp_max_enabled = 0u;

    assert(rt_time_init_ex(&ctx, &src, &cfg) == RT_TIME_OK);

    assert(rt_time_step_delta(&ctx, 350u, &step) == RT_TIME_OK);
    assert(step.ticks_advanced == 21u);
    assert(step.frames_advanced == 10u);
    assert(step.tick_total == 21u);
    assert(step.frame_total == 10u);
    assert(step.tick_phase_q0_32 == 0u);
    assert(step.frame_phase_q0_32 == (rt_time_phase)0x80000000UL);
    assert(fixed_ms(step.raw_real_delta_fixed) == 350u);
    assert(fixed_ms(step.sim_real_delta_fixed) == 350u);

    assert(rt_time_step_delta(&ctx, 50u, &step) == RT_TIME_OK);
    assert(step.ticks_advanced == 3u);
    assert(step.frames_advanced == 2u);
    assert(step.tick_total == 24u);
    assert(step.frame_total == 12u);
    assert(step.frame_phase_q0_32 == 0u);
}

static void test_timer_counts_all_fires(void)
{
    fake_clock clock_state;
    rt_time_source src;
    rt_time_context ctx;
    rt_time_config cfg;
    rt_timer timer;
    int fires;

    clock_state.counter = 0u;
    make_source(&src, &clock_state, 1000u, 64u);
    rt_time_config_default(&cfg);
    cfg.max_step_fixed = (rt_time_fixed)0;
    cfg.delta_max_fixed = (rt_time_fixed)0;
    cfg.clamp_enabled = 0u;
    cfg.clamp_max_enabled = 0u;
    assert(rt_time_init_ex(&ctx, &src, &cfg) == RT_TIME_OK);

    rt_timer_init(&timer);
    rt_timer_start(&timer, &ctx, rt_time_fixed_from_millis(50u), 1);

    assert(rt_time_step_delta(&ctx, 250u, (rt_time_step_result*)0) == RT_TIME_OK);
    fires = rt_timer_update_count(&timer, &ctx);
    assert(fires == 5);
    assert(rt_timer_is_active(&timer));
    assert(fixed_ms(rt_timer_remaining(&timer)) == 50u);
}

static void test_fixed_step_helper(void)
{
    fake_clock clock_state;
    rt_time_source src;
    rt_time_context ctx;
    rt_time_config cfg;
    rt_fixed_step fs;
    int steps;

    clock_state.counter = 0u;
    make_source(&src, &clock_state, 1000u, 64u);
    rt_time_config_default(&cfg);
    cfg.max_step_fixed = (rt_time_fixed)0;
    cfg.delta_max_fixed = (rt_time_fixed)0;
    cfg.clamp_enabled = 0u;
    cfg.clamp_max_enabled = 0u;
    assert(rt_time_init_ex(&ctx, &src, &cfg) == RT_TIME_OK);

    rt_fixed_step_init(&fs, rt_time_fixed_from_millis(100u), 0);

    assert(rt_time_step_delta(&ctx, 350u, (rt_time_step_result*)0) == RT_TIME_OK);
    steps = rt_fixed_step_update(&fs, &ctx);
    assert(steps == 3);
    assert(rt_fixed_step_alpha(&fs) > (rt_time_phase)0x7F000000UL);
    assert(rt_fixed_step_alpha(&fs) < (rt_time_phase)0x81000000UL);
    assert(rt_fixed_step_total_steps(&fs) == 3u);
}

static void test_fixed_scheduler_and_pacing(void)
{
    fake_clock clock_state;
    rt_time_source src;
    rt_time_context ctx;
    rt_time_config cfg;
    rt_time_step_result step;

    clock_state.counter = 0u;
    make_source(&src, &clock_state, 1000u, 64u);

    rt_time_config_default(&cfg);
    cfg.max_step_fixed = (rt_time_fixed)0;
    cfg.delta_max_fixed = (rt_time_fixed)0;
    cfg.clamp_enabled = 0u;
    cfg.clamp_max_enabled = 0u;
    cfg.target_step_fixed = rt_time_fixed_from_millis(100u);
    cfg.max_updates_per_frame = 4u;

    assert(rt_time_init_ex(&ctx, &src, &cfg) == RT_TIME_OK);

    assert(rt_time_step_delta(&ctx, 350u, &step) == RT_TIME_OK);
    assert(step.updates_to_run == 3u);
    assert(fixed_ms(step.scheduled_delta) == 300u);
    assert(fixed_ms(step.residual_time) == 50u);
    assert(fixed_ms(step.host_time) == 350u);
    assert(fixed_ms(step.sim_time) == 300u);
    assert((step.flags & RT_TIME_STATUS_CATCH_UP) != 0u);
    assert(step.pacing_result.should_sleep == 0u);

    assert(rt_time_step_delta(&ctx, 20u, &step) == RT_TIME_OK);
    assert(step.updates_to_run == 0u);
    assert(fixed_ms(step.residual_time) == 70u);
    assert(fixed_ms(step.sleep_hint) == 30u);
    assert(step.pacing_result.should_sleep == 1u);
    assert((step.flags & RT_TIME_STATUS_UNDER_RUN) != 0u);
}

static void test_max_updates_drop_backlog(void)
{
    fake_clock clock_state;
    rt_time_source src;
    rt_time_context ctx;
    rt_time_config cfg;
    rt_time_step_result step;

    clock_state.counter = 0u;
    make_source(&src, &clock_state, 1000u, 64u);

    rt_time_config_default(&cfg);
    cfg.max_step_fixed = (rt_time_fixed)0;
    cfg.delta_max_fixed = (rt_time_fixed)0;
    cfg.clamp_enabled = 0u;
    cfg.clamp_max_enabled = 0u;
    cfg.target_step_fixed = rt_time_fixed_from_millis(100u);
    cfg.max_updates_per_frame = 2u;

    assert(rt_time_init_ex(&ctx, &src, &cfg) == RT_TIME_OK);

    assert(rt_time_step_delta(&ctx, 450u, &step) == RT_TIME_OK);
    assert(step.updates_to_run == 2u);
    assert((step.flags & RT_TIME_STATUS_MAX_UPDATES_HIT) != 0u);
    assert(fixed_ms(step.scheduled_delta) == 200u);
    assert(fixed_ms(step.residual_time) == 50u);
    assert(fixed_ms(rt_time_get_sim_time(&ctx)) == 200u);
    assert(rt_time_num_max_update_hits(&ctx) == 1u);
    assert(rt_time_dropped_sim_steps(&ctx) == 2u);
}

static void test_regression_policies(void)
{
    fake_clock clock_state;
    rt_time_source src;
    rt_time_context ctx;
    rt_time_config cfg;
    rt_time_step_result step;

    clock_state.counter = 100u;
    make_source(&src, &clock_state, 1000u, 64u);
    rt_time_config_default(&cfg);
    cfg.regression_policy = RT_TIME_REGRESSION_HOLD;
    assert(rt_time_init_ex(&ctx, &src, &cfg) == RT_TIME_OK);

    assert(rt_time_step_counter(&ctx, 90u, &step) == RT_TIME_OK);
    assert(step.raw_ticks_delta == 0u);
    assert((step.flags & RT_TIME_STATUS_REGRESSION) != 0u);
    assert(rt_time_step_counter(&ctx, 101u, &step) == RT_TIME_OK);
    assert(step.raw_ticks_delta == 1u);

    clock_state.counter = 100u;
    make_source(&src, &clock_state, 1000u, 64u);
    rt_time_config_default(&cfg);
    cfg.regression_policy = RT_TIME_REGRESSION_CLAMP;
    assert(rt_time_init_ex(&ctx, &src, &cfg) == RT_TIME_OK);

    assert(rt_time_step_counter(&ctx, 90u, &step) == RT_TIME_OK);
    assert(step.raw_ticks_delta == 0u);
    assert(rt_time_step_counter(&ctx, 101u, &step) == RT_TIME_OK);
    assert(step.raw_ticks_delta == 11u);

    clock_state.counter = 100u;
    make_source(&src, &clock_state, 1000u, 64u);
    rt_time_config_default(&cfg);
    cfg.regression_policy = RT_TIME_REGRESSION_REJECT;
    assert(rt_time_init_ex(&ctx, &src, &cfg) == RT_TIME_OK);

    assert(rt_time_step_counter(&ctx, 90u, &step) == RT_TIME_OK);
    assert((step.flags & RT_TIME_STATUS_REJECTED_SAMPLE) != 0u);
    assert(rt_time_step_counter(&ctx, 101u, &step) == RT_TIME_OK);
    assert(step.raw_ticks_delta == 1u);
}

static void test_manual_source_and_explicit_timer_domains(void)
{
    rt_time_manual_source manual;
    rt_time_source src;
    rt_time_sample_result sample;
    rt_time_context ctx;
    rt_time_config cfg;
    rt_time_step_result step;
    rt_timer sim_timer;
    rt_timer host_timer;

    rt_time_source_manual_init(&src, &manual, 1000u, 32u);
    rt_time_source_manual_set(&src, &manual, 42u);
    assert(rt_time_sample(&src, &sample) == RT_TIME_OK);
    assert(sample.counter == 42u);

    rt_time_config_default(&cfg);
    cfg.max_step_fixed = (rt_time_fixed)0;
    cfg.delta_max_fixed = (rt_time_fixed)0;
    cfg.clamp_enabled = 0u;
    cfg.clamp_max_enabled = 0u;
    cfg.target_step_fixed = rt_time_fixed_from_millis(100u);
    assert(rt_time_init_ex(&ctx, &src, &cfg) == RT_TIME_OK);

    rt_timer_init(&sim_timer);
    rt_timer_set_domain(&sim_timer, RT_TIME_DOMAIN_SIM);
    rt_timer_start(&sim_timer, &ctx, rt_time_fixed_from_millis(150u), 0);

    rt_timer_init(&host_timer);
    rt_timer_set_domain(&host_timer, RT_TIME_DOMAIN_HOST);
    rt_timer_start(&host_timer, &ctx, rt_time_fixed_from_millis(150u), 0);

    rt_time_source_manual_advance(&src, &manual, 150u);
    assert(rt_time_step(&ctx, &step) == RT_TIME_OK);
    assert(fixed_ms(step.host_time) == 150u);
    assert(fixed_ms(step.sim_time) == 100u);
    assert(rt_timer_tick(&host_timer, &ctx) == 1);
    assert(rt_timer_expired(&host_timer));
    assert(rt_timer_tick(&sim_timer, &ctx) == 0);
    assert(!rt_timer_expired(&sim_timer));

    rt_time_source_manual_advance(&src, &manual, 50u);
    assert(rt_time_step(&ctx, &step) == RT_TIME_OK);
    assert(rt_timer_tick(&sim_timer, &ctx) == 1);
    assert(rt_timer_expired(&sim_timer));
    assert(rt_timer_total_fires(&sim_timer) == 1u);
}

int main(void)
{
    test_compat_raw_pause_scale();
    test_wrap_and_regression();
    test_runtime_tick_frame_phase();
    test_timer_counts_all_fires();
    test_fixed_step_helper();
    test_fixed_scheduler_and_pacing();
    test_max_updates_drop_backlog();
    test_regression_policies();
    test_manual_source_and_explicit_timer_domains();

    puts("rt_time tests: OK");
    return 0;
}
