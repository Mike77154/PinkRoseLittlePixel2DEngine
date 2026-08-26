#include <stdio.h>
#include "gk89.h"

#define OBJ_PLAYER 1
#define OBJ_WALL 2
#define OBJ_ENEMY 3

int main(void)
{
    gk89_world world;
    gk89_probe probe;
    int player;
    int wall;
    int enemy;

    gk89_world_init(&world);

    player = gk89_world_add(&world, OBJ_PLAYER,
                            GK89_FROM_INT(16), GK89_FROM_INT(16),
                            GK89_FROM_INT(8), GK89_FROM_INT(8), 0u);
    wall = gk89_world_add(&world, OBJ_WALL,
                          GK89_FROM_INT(16), GK89_FROM_INT(32),
                          GK89_FROM_INT(64), GK89_FROM_INT(8), GK89_FLAG_SOLID);
    enemy = gk89_world_add(&world, OBJ_ENEMY,
                           GK89_FROM_INT(40), GK89_FROM_INT(16),
                           GK89_FROM_INT(8), GK89_FROM_INT(8), GK89_FLAG_TRIGGER);
    (void)wall;
    (void)enemy;

    printf("GK89 version: %s\n", GK89_VERSION_STRING);

    if (gk_gm_place_free(&world, player, GK89_FROM_INT(16), GK89_FROM_INT(17))) {
        printf("GM place_free: free\n");
    } else {
        printf("GM place_free: blocked\n");
    }

    gk89_probe_at(&world, player, GK89_FROM_INT(16), GK89_FROM_INT(24), GK89_TARGET_SOLID, &probe);
    printf("Probe hit=%d hit_id=%d count=%d floor=%d wall=%d ceiling=%d\n",
           probe.hit, probe.hit_id, probe.count, probe.on_floor, probe.by_wall, probe.under_ceiling);

    gk89_obj_set_vel(&world, player, GK89_FROM_INT(2), GK89_FROM_INT(0));
    gk89_update_contacts(&world, player);
    printf("Construct isMoving=%d isOnFloor=%d isByWallAny=%d\n",
           gk_c3_isMoving(&world, player),
           gk_c3_isOnFloor(&world, player),
           gk_c3_isByWall(&world, player, GK89_SIDE_ANY));

    if (gk89_probe_line(&world, player,
                        GK89_FROM_INT(16), GK89_FROM_INT(20),
                        GK89_FROM_INT(48), GK89_FROM_INT(20),
                        OBJ_ENEMY, &probe)) {
        printf("Line probe saw enemy id=%d\n", probe.hit_id);
    }

    return 0;
}
