#include <stdio.h>
#include "gk89.h"

#define OBJ_PLAYER 1
#define OBJ_TILE_SOLID 50

int main(void)
{
    gk89_tilemap map;
    gk89_world world;
    int player;
    int baked;

    gk89_tilemap_init(&map, 8, 4, GK89_FROM_INT(16), GK89_FROM_INT(16));
    gk89_world_init(&world);

    gk89_tilemap_set(&map, 1, 2, GK89_TILE_SOLID);
    gk89_tilemap_set(&map, 2, 2, GK89_TILE_SOLID);
    gk89_tilemap_set(&map, 3, 2, GK89_TILE_SOLID);

    player = gk89_world_add(&world, OBJ_PLAYER,
                            GK89_FROM_INT(16), GK89_FROM_INT(16),
                            GK89_FROM_INT(8), GK89_FROM_INT(8), 0u);

    baked = gk89_tilemap_bake_to_world(&map, &world, OBJ_TILE_SOLID,
                                        GK89_TILE_SOLID, GK89_FLAG_SOLID, -1);
    printf("Baked solid tiles: %d\n", baked);

    if (gk89_tilemap_rect(&map, world.objects[player].rect, GK89_TILE_SOLID)) {
        printf("tilemap_rect: player is inside a solid tile\n");
    } else {
        printf("tilemap_rect: player is clear\n");
    }

    if (!gk_gm_place_free(&world, player, GK89_FROM_INT(16), GK89_FROM_INT(32))) {
        printf("GM-style place_free sees baked tile solids\n");
    }

    return 0;
}
