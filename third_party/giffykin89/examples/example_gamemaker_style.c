#include <stdio.h>
#include "gk89.h"

#define OBJ_PLAYER 1
#define OBJ_WALL 2
#define OBJ_ENEMY 3

int main(void)
{
    gk89_world world;
    int player;
    int wall;
    int enemy;
    int hit;

    gk89_world_init(&world);

    player = gk89_world_add(&world, OBJ_PLAYER,
        GK89_FROM_INT(0), GK89_FROM_INT(0),
        GK89_FROM_INT(16), GK89_FROM_INT(16), 0u);

    wall = gk89_world_add(&world, OBJ_WALL,
        GK89_FROM_INT(16), GK89_FROM_INT(0),
        GK89_FROM_INT(16), GK89_FROM_INT(16), GK89_FLAG_SOLID);

    enemy = gk89_world_add(&world, OBJ_ENEMY,
        GK89_FROM_INT(0), GK89_FROM_INT(24),
        GK89_FROM_INT(16), GK89_FROM_INT(16), 0u);

    (void)wall;
    (void)enemy;

    if (gk_gm_place_meeting(&world, player, GK89_FROM_INT(16), GK89_FROM_INT(0), OBJ_WALL)) {
        printf("place_meeting: wall found\n");
    }

    if (!gk_gm_place_free(&world, player, GK89_FROM_INT(16), GK89_FROM_INT(0))) {
        printf("place_free: blocked by solid\n");
    }

    if (gk_gm_place_empty(&world, player, GK89_FROM_INT(64), GK89_FROM_INT(0), GK89_ID_NONE)) {
        printf("place_empty: empty space\n");
    }

    hit = gk_gm_instance_place(&world, player, GK89_FROM_INT(0), GK89_FROM_INT(24), OBJ_ENEMY);
    if (hit != GK89_ID_NONE) {
        printf("instance_place: hit id %d\n", hit);
    }

    return 0;
}
