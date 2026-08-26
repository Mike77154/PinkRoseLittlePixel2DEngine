#include <stdio.h>
#include "gp2d.h"

#define BODY_CAP 16
#define SPRING_CAP 16
#define DIST_CAP 16

static long q_to_milli(gp2_q q)
{
    return (long)((q * (gp2_q)1000) / GP2_Q_ONE);
}

static int assert_range(const char *name, gp2_q value, gp2_q lo, gp2_q hi)
{
    if (value < lo || value > hi) {
        printf("FAIL %s got %ld.%03ld\n", name, q_to_milli(value) / 1000, q_to_milli(value) % 1000);
        return 1;
    }
    return 0;
}

int main(void)
{
    gp2_body bodies[BODY_CAP];
    gp2_spring springs[SPRING_CAP];
    gp2_distance distances[DIST_CAP];
    gp2_world w;
    gp2_body_def bd;
    gp2_spring_def sd;
    gp2_distance_def dd;
    gp2_body *b;
    int id;
    int id2;
    int i;
    int fails;

    fails = 0;

    gp2_world_init(&w, bodies, BODY_CAP, springs, SPRING_CAP, distances, DIST_CAP);
    w.gravity = gp2_v2((gp2_q)0, gp2_qi(600));
    w.substeps = 4;
    w.constraint_iterations = 6;

    bd = gp2_body_def_make();
    bd.position = gp2_v2(gp2_qi(0), gp2_qi(0));
    bd.mass = gp2_qi(2);
    bd.linear_damping = gp2_qr(5, 100);
    id = gp2_world_add_body(&w, &bd);
    if (id < 0) {
        printf("FAIL add body\n");
        return 1;
    }

    b = gp2_world_body(&w, id);
    for (i = 0; i < 60; ++i) {
        gp2_world_step_fixed(&w);
    }
    fails += assert_range("gravity y", b->position.y, gp2_qi(250), gp2_qi(400));

    gp2_body_stop(b);
    b->position = gp2_v2_zero();
    b->dry_friction = gp2_qi(100);
    b->gravity_scale = GP2_Q_ZERO;
    b->velocity = gp2_v2(gp2_qi(200), (gp2_q)0);
    for (i = 0; i < 120; ++i) {
        gp2_world_step_fixed(&w);
    }
    fails += assert_range("friction stop", gp2_v2_len(b->velocity), (gp2_q)0, gp2_qi(5));

    gp2_world_clear(&w);
    bd = gp2_body_def_make();
    bd.gravity_scale = GP2_Q_ZERO;
    bd.position = gp2_v2(gp2_qi(100), (gp2_q)0);
    id = gp2_world_add_body(&w, &bd);
    bd.position = gp2_v2(gp2_qi(200), (gp2_q)0);
    id2 = gp2_world_add_body(&w, &bd);
    dd = gp2_distance_def_make();
    dd.a = id;
    dd.b = id2;
    dd.rest_length = gp2_qi(64);
    dd.stiffness = GP2_Q_ONE;
    gp2_world_add_distance(&w, &dd);
    for (i = 0; i < 10; ++i) {
        gp2_world_step_fixed(&w);
    }
    fails += assert_range("distance", gp2_v2_len(gp2_v2_sub(w.bodies[id2].position, w.bodies[id].position)), gp2_qi(63), gp2_qi(65));

    gp2_world_clear(&w);
    bd = gp2_body_def_make();
    bd.gravity_scale = GP2_Q_ZERO;
    bd.position = gp2_v2(gp2_qi(100), gp2_qi(0));
    id = gp2_world_add_body(&w, &bd);
    sd = gp2_spring_def_make();
    sd.a = id;
    sd.b = GP2_ANCHOR_WORLD;
    sd.offset_b = gp2_v2(gp2_qi(0), gp2_qi(0));
    sd.rest_length = gp2_qi(0);
    sd.stiffness = gp2_qi(12);
    sd.damping = gp2_qi(6);
    gp2_world_add_spring(&w, &sd);
    for (i = 0; i < 180; ++i) {
        gp2_world_step_fixed(&w);
    }
    fails += assert_range("spring home", gp2_v2_len(w.bodies[id].position), (gp2_q)0, gp2_qi(20));

    if (fails == 0) {
        printf("PASS gp2d tests\n");
    }
    return fails == 0 ? 0 : 1;
}
