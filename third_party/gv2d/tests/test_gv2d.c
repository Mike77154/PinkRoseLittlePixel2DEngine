#include <assert.h>
#include <stdio.h>
#include "gv2d/gv2d.h"

#define MASK_A 0x01UL
#define MASK_B 0x02UL

static gv2d_fx fx(long n)
{
    return gv2d_fx_from_int(n);
}

static void test_cone_basic(void)
{
    gv2d_vec2 origin;
    gv2d_vec2 forward;
    gv2d_vec2 front;
    gv2d_vec2 side;
    gv2d_vec2 back;

    origin = gv2d_vec2_make(0, 0);
    forward = gv2d_vec2_make(GV2D_FX_ONE, 0);
    front = gv2d_vec2_make(fx(5), 0);
    side = gv2d_vec2_make(fx(5), fx(6));
    back = gv2d_vec2_make(fx(-1), 0);

    assert(gv2d_in_cone(origin, forward, front, GV2D_TAN_FOV_90, 0, 0) == GV2D_TRUE);
    assert(gv2d_in_cone(origin, forward, side, GV2D_TAN_FOV_90, 0, 0) == GV2D_FALSE);
    assert(gv2d_in_cone(origin, forward, back, GV2D_TAN_FOV_160, 0, 0) == GV2D_FALSE);
}

static void test_range(void)
{
    gv2d_vec2 origin;
    gv2d_vec2 nearp;
    gv2d_vec2 farp;

    origin = gv2d_vec2_make(0, 0);
    nearp = gv2d_vec2_make(fx(3), fx(4));
    farp = gv2d_vec2_make(fx(4), fx(4));

    assert(gv2d_in_range(origin, nearp, fx(5), 0) == GV2D_TRUE);
    assert(gv2d_in_range(origin, farp, fx(5), 0) == GV2D_FALSE);
    assert(gv2d_in_range(origin, farp, fx(5), fx(1)) == GV2D_TRUE);
}

static void test_grid_los(void)
{
    static const unsigned char map[5 * 3] = {
        0,0,0,0,0,
        0,0,1,0,0,
        0,0,0,0,0
    };
    gv2d_grid grid;
    gv2d_vec2 a;
    gv2d_vec2 b;

    grid.cells = map;
    grid.width = 5;
    grid.height = 3;
    grid.solid_mask = 1u;
    grid.tile_size = GV2D_FX_ONE;
    grid.out_of_bounds_blocked = GV2D_TRUE;
    grid.ignore_start_tile = GV2D_TRUE;
    grid.ignore_end_tile = GV2D_TRUE;

    a = gv2d_vec2_make(fx(0), fx(1));
    b = gv2d_vec2_make(fx(4), fx(1));
    assert(gv2d_grid_raycast_blocked(&grid, a, b, 0, 0) == GV2D_TRUE);

    a = gv2d_vec2_make(fx(0), fx(0));
    b = gv2d_vec2_make(fx(4), fx(0));
    assert(gv2d_grid_raycast_blocked(&grid, a, b, 0, 0) == GV2D_FALSE);
}

static void test_sensor_is_target_agnostic(void)
{
    gv2d_sensor sensor;
    gv2d_target targets[3];
    gv2d_hit hits[3];
    gv2d_query query;
    int n;

    gv2d_sensor_defaults(&sensor);
    sensor.owner_id = 7;
    sensor.detect_mask = MASK_A;
    sensor.flags = GV2D_SENSOR_SKIP_DISABLED;
    sensor.origin = gv2d_vec2_make(0, 0);
    sensor.forward = gv2d_vec2_make(GV2D_FX_ONE, 0);
    sensor.range = fx(8);
    sensor.fov_tan = GV2D_TAN_FOV_90;

    targets[0].id = 7;
    targets[0].mask = MASK_A;
    targets[0].center = gv2d_vec2_make(fx(1), 0);
    targets[0].radius = 0;
    targets[0].flags = 0u;

    targets[1].id = 20;
    targets[1].mask = MASK_A;
    targets[1].center = gv2d_vec2_make(fx(5), 0);
    targets[1].radius = 0;
    targets[1].flags = 0u;

    targets[2].id = 30;
    targets[2].mask = MASK_B;
    targets[2].center = gv2d_vec2_make(fx(4), 0);
    targets[2].radius = 0;
    targets[2].flags = 0u;

    n = gv2d_sensor_query(&sensor, targets, 3, 0, hits, 3, &query);

    assert(n == 1);
    assert(query.detected == 1);
    assert(hits[0].target_id == 20);
}

static void test_memory(void)
{
    gv2d_memory memory;
    gv2d_memory_config config;
    gv2d_query query;
    gv2d_hit hits[1];

    gv2d_memory_config_defaults(&config);
    gv2d_memory_clear(&memory);
    gv2d_query_clear(&query);

    hits[0].target_id = 99;
    hits[0].target_center = gv2d_vec2_make(fx(2), fx(3));
    hits[0].kind = GV2D_HIT_KIND_CORE_CONE;
    query.best_hit_index = 0;

    gv2d_memory_update_from_query(&memory, &config, hits, &query);
    assert(memory.has_contact == GV2D_TRUE);
    assert(memory.target_id == 99);
    assert(memory.suspicion > 0);

    gv2d_query_clear(&query);
    gv2d_memory_update_from_query(&memory, &config, hits, &query);
    assert(memory.ticks_since_seen == 1u);
}

int main(void)
{
    test_cone_basic();
    test_range();
    test_grid_los();
    test_sensor_is_target_agnostic();
    test_memory();

    puts("gv2d tests OK");
    return 0;
}
