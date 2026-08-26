#include <stdio.h>
#include "gv2d/gv2d.h"

#define MASK_ACTOR 0x01UL
#define MAP_W 10
#define MAP_H 7

static gv2d_fx fx(long n)
{
    return gv2d_fx_from_int(n);
}

static void print_hit(const gv2d_hit *hit)
{
    const char *kind;

    kind = "none";
    if (hit->kind == GV2D_HIT_KIND_NEAR_360) {
        kind = "near360";
    } else if (hit->kind == GV2D_HIT_KIND_CORE_CONE) {
        kind = "core_cone";
    } else if (hit->kind == GV2D_HIT_KIND_PERIPHERAL) {
        kind = "peripheral";
    }

    printf("hit target=%d kind=%s x=%ld y=%ld score=%ld\n",
        hit->target_id,
        kind,
        gv2d_fx_to_int(hit->target_center.x),
        gv2d_fx_to_int(hit->target_center.y),
        (long)hit->score);
}

int main(void)
{
    static const unsigned char map[MAP_W * MAP_H] = {
        1,1,1,1,1,1,1,1,1,1,
        1,0,0,0,0,0,0,0,0,1,
        1,0,0,0,1,1,1,0,0,1,
        1,0,0,0,0,0,0,0,0,1,
        1,0,0,0,1,0,0,0,0,1,
        1,0,0,0,1,0,0,0,0,1,
        1,1,1,1,1,1,1,1,1,1
    };

    gv2d_grid grid;
    gv2d_world world;
    gv2d_sensor sensor;
    gv2d_target targets[4];
    gv2d_hit hits[4];
    gv2d_query query;
    int written;
    int i;

    grid.cells = map;
    grid.width = MAP_W;
    grid.height = MAP_H;
    grid.solid_mask = 1u;
    grid.tile_size = GV2D_FX_ONE;
    grid.out_of_bounds_blocked = GV2D_TRUE;
    grid.ignore_start_tile = GV2D_TRUE;
    grid.ignore_end_tile = GV2D_TRUE;

    world.user = &grid;
    world.raycast_blocked = gv2d_grid_raycast_blocked;
    world.target_filter = 0;

    gv2d_sensor_defaults(&sensor);
    sensor.owner_id = 100;
    sensor.detect_mask = MASK_ACTOR;
    sensor.flags = GV2D_SENSOR_REQUIRE_LOS |
                   GV2D_SENSOR_USE_NEAR_360 |
                   GV2D_SENSOR_USE_PERIPHERAL_CONE |
                   GV2D_SENSOR_LOS_FOR_PERIPHERAL |
                   GV2D_SENSOR_SKIP_DISABLED;
    sensor.origin = gv2d_vec2_make(fx(2), fx(3));
    sensor.forward = gv2d_vec2_make(GV2D_FX_ONE, 0);
    sensor.range = fx(7);
    sensor.near_range = fx(1);
    sensor.peripheral_range = fx(4);
    sensor.fov_tan = GV2D_TAN_FOV_90;
    sensor.peripheral_tan = GV2D_TAN_FOV_150;

    targets[0].id = 1;
    targets[0].mask = MASK_ACTOR;
    targets[0].center = gv2d_vec2_make(fx(6), fx(3));
    targets[0].radius = 0;
    targets[0].flags = 0u;

    targets[1].id = 2;
    targets[1].mask = MASK_ACTOR;
    targets[1].center = gv2d_vec2_make(fx(6), fx(1));
    targets[1].radius = 0;
    targets[1].flags = 0u;

    targets[2].id = 3;
    targets[2].mask = MASK_ACTOR;
    targets[2].center = gv2d_vec2_make(fx(1), fx(3));
    targets[2].radius = 0;
    targets[2].flags = 0u;

    targets[3].id = 4;
    targets[3].mask = MASK_ACTOR;
    targets[3].center = gv2d_vec2_make(fx(4), fx(5));
    targets[3].radius = 0;
    targets[3].flags = 0u;

    written = gv2d_sensor_query(&sensor, targets, 4, &world, hits, 4, &query);

    printf("candidates=%d tested=%d detected=%d written=%d best=%d\n",
        query.candidates,
        query.tested,
        query.detected,
        written,
        query.best_target_id);

    for (i = 0; i < written; ++i) {
        print_hit(&hits[i]);
    }

    return 0;
}
