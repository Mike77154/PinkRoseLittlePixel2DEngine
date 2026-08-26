#include <stdio.h>
#include "gk89.h"

#define OBJ_PLAYER 1
#define OBJ_WALL 2

int main(void)
{
    gk89_world world;
    int player;
    int floor_id;

    gk89_world_init(&world);

    player = gk89_world_add(&world, OBJ_PLAYER,
        GK89_FROM_INT(0), GK89_FROM_INT(0),
        GK89_FROM_INT(16), GK89_FROM_INT(16), 0u);

    floor_id = gk89_world_add(&world, OBJ_WALL,
        GK89_FROM_INT(0), GK89_FROM_INT(16),
        GK89_FROM_INT(64), GK89_FROM_INT(16), GK89_FLAG_SOLID);

    (void)floor_id;

    if (gk_is_on_floor(&world, player)) {
        printf("GK style: on floor\n");
    }

    if (gk_can_move(&world, player, GK89_FROM_INT(4), 0)) {
        gk_move_slide_solid(&world, player, GK89_FROM_INT(4), 0);
    }

    printf("player x=%d y=%d\n",
        GK89_TO_INT(gk89_world_get(&world, player)->rect.x),
        GK89_TO_INT(gk89_world_get(&world, player)->rect.y));

    return 0;
}
