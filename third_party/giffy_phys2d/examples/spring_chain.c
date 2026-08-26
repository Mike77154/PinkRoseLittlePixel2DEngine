#include <stdio.h>
#include "gp2d.h"

#define BODY_CAP 12
#define SPRING_CAP 12
#define DIST_CAP 12

static long qwhole(gp2_q q)
{
    return (long)(q >> GP2_Q_SHIFT);
}

int main(void)
{
    gp2_body bodies[BODY_CAP];
    gp2_spring springs[SPRING_CAP];
    gp2_distance distances[DIST_CAP];
    gp2_world world;
    gp2_body_def bd;
    gp2_spring_def sd;
    int a;
    int b;
    int i;

    gp2_world_init(&world, bodies, BODY_CAP, springs, SPRING_CAP, distances, DIST_CAP);
    world.fixed_dt = gp2_qr(1, 60);
    world.gravity = gp2_v2((gp2_q)0, gp2_qi(0));
    world.substeps = 4;

    bd = gp2_body_def_make();
    bd.gravity_scale = GP2_Q_ZERO;
    bd.position = gp2_v2(gp2_qi(120), gp2_qi(0));
    a = gp2_world_add_body(&world, &bd);

    bd.position = gp2_v2(gp2_qi(220), gp2_qi(0));
    b = gp2_world_add_body(&world, &bd);

    sd = gp2_spring_def_make();
    sd.a = a;
    sd.b = GP2_ANCHOR_WORLD;
    sd.offset_b = gp2_v2((gp2_q)0, (gp2_q)0);
    sd.rest_length = gp2_qi(80);
    sd.stiffness = gp2_qi(18);
    sd.damping = gp2_qi(5);
    gp2_world_add_spring(&world, &sd);

    sd = gp2_spring_def_make();
    sd.a = a;
    sd.b = b;
    sd.rest_length = gp2_qi(64);
    sd.stiffness = gp2_qi(20);
    sd.damping = gp2_qi(6);
    gp2_world_add_spring(&world, &sd);

    for (i = 0; i < 180; ++i) {
        gp2_world_step_fixed(&world);
    }

    printf("a=(%ld,%ld) b=(%ld,%ld)\n",
           qwhole(world.bodies[a].position.x), qwhole(world.bodies[a].position.y),
           qwhole(world.bodies[b].position.x), qwhole(world.bodies[b].position.y));
    return 0;
}
