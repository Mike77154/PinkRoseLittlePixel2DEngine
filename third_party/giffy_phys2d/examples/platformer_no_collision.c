#include <stdio.h>
#include "gp2d.h"

#define BODY_CAP 8
#define SPRING_CAP 4
#define DIST_CAP 4

static void print_q(const char *label, gp2_q q)
{
    long whole;
    long frac;
    gp2_q a;
    a = q < (gp2_q)0 ? (gp2_q)-q : q;
    whole = (long)(a >> GP2_Q_SHIFT);
    frac = (long)(((a & (gp2_q)65535) * (gp2_q)1000) / GP2_Q_ONE);
    printf("%s%s%ld.%03ld", label, q < (gp2_q)0 ? "-" : "", whole, frac);
}

int main(void)
{
    gp2_body bodies[BODY_CAP];
    gp2_spring springs[SPRING_CAP];
    gp2_distance distances[DIST_CAP];
    gp2_world world;
    gp2_body_def def;
    gp2_jump_desc jump_desc;
    gp2_jump_state jump;
    gp2_body *player;
    int player_id;
    int frame;
    int grounded;
    int jump_down;
    int jump_held;
    gp2_vec2 input;

    gp2_world_init(&world, bodies, BODY_CAP, springs, SPRING_CAP, distances, DIST_CAP);
    world.fixed_dt = gp2_qr(1, 60);
    world.gravity = gp2_v2((gp2_q)0, gp2_qi(980));
    world.substeps = 3;
    world.constraint_iterations = 4;

    def = gp2_body_def_make();
    def.position = gp2_v2(gp2_qi(0), gp2_qi(0));
    def.mass = gp2_qi(1);
    def.linear_damping = gp2_qr(2, 100);
    def.max_speed = gp2_qi(360);
    player_id = gp2_world_add_body(&world, &def);
    player = gp2_world_body(&world, player_id);

    jump_desc = gp2_jump_desc_make();
    gp2_jump_init(&jump);

    for (frame = 0; frame < 120; ++frame) {
        grounded = frame < 8 ? GP2_TRUE : GP2_FALSE;
        jump_down = frame == 2 ? GP2_TRUE : GP2_FALSE;
        jump_held = frame < 30 ? GP2_TRUE : GP2_FALSE;
        input = gp2_v2(GP2_Q_ONE, (gp2_q)0);

        gp2_move_input(player, input, gp2_qi(180), gp2_qi(900), world.fixed_dt);
        gp2_jump_update(&jump, player, &jump_desc, world.fixed_dt, grounded, jump_down, jump_held);
        gp2_world_step_fixed(&world);

        if ((frame % 15) == 0) {
            printf("frame %d ", frame);
            print_q("x=", player->position.x);
            printf(" ");
            print_q("y=", player->position.y);
            printf(" ");
            print_q("vy=", player->velocity.y);
            printf("\n");
        }
    }

    return 0;
}
