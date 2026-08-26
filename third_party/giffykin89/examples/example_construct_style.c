#include <stdio.h>
#include "gk89.h"

#define OBJ_PLAYER 1
#define OBJ_SOLID 2

int main(void)
{
    gk89_world world;
    int player;
    int floor_id;
    int right_wall;

    gk89_world_init(&world);

    player = gk89_world_add(&world, OBJ_PLAYER,
        GK89_FROM_INT(16), GK89_FROM_INT(0),
        GK89_FROM_INT(16), GK89_FROM_INT(16), GK89_FLAG_PLATFORM);

    floor_id = gk89_world_add(&world, OBJ_SOLID,
        GK89_FROM_INT(0), GK89_FROM_INT(16),
        GK89_FROM_INT(128), GK89_FROM_INT(16), GK89_FLAG_SOLID);

    right_wall = gk89_world_add(&world, OBJ_SOLID,
        GK89_FROM_INT(32), GK89_FROM_INT(0),
        GK89_FROM_INT(16), GK89_FROM_INT(16), GK89_FLAG_SOLID);

    (void)floor_id;
    (void)right_wall;

    gk89_update_contacts(&world, player);

    if (gk_c3_platform_is_on_floor(&world, player)) {
        printf("Construct Platform: Is on floor\n");
    }

    if (gk_c3_platform_is_by_wall(&world, player, GK89_SIDE_RIGHT)) {
        printf("Construct Platform: Is by wall right\n");
    }

    gk_c3_platform_set_jump_strength(&world, player, GK89_FROM_INT(6));
    gk_c3_platform_simulate_control(&world, player, GK89_CONTROL_JUMP);

    if (gk_c3_platform_is_jumping(&world, player)) {
        printf("Construct Platform: Is jumping\n");
    }

    return 0;
}
