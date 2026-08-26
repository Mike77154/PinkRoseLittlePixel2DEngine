#include <stdio.h>
#include "gk89.h"

#define OBJ_PLAYER 1
#define OBJ_ENEMY 2
#define FAMILY_ACTOR 10

int main(void)
{
    gk89_world world;
    gk89_filter filter;
    gk89_result_list hits;
    int player;
    int enemy_a;
    int enemy_b;

    gk89_world_init(&world);

    player = gk89_world_add(&world, OBJ_PLAYER,
                            GK89_FROM_INT(0), GK89_FROM_INT(0),
                            GK89_FROM_INT(8), GK89_FROM_INT(8), 0u);
    enemy_a = gk89_world_add(&world, OBJ_ENEMY,
                             GK89_FROM_INT(8), GK89_FROM_INT(0),
                             GK89_FROM_INT(8), GK89_FROM_INT(8), GK89_FLAG_TRIGGER);
    enemy_b = gk89_world_add(&world, OBJ_ENEMY,
                             GK89_FROM_INT(16), GK89_FROM_INT(0),
                             GK89_FROM_INT(8), GK89_FROM_INT(8), GK89_FLAG_TRIGGER);

    gk89_family_set(&world, enemy_a, FAMILY_ACTOR);
    gk89_family_set(&world, enemy_b, FAMILY_ACTOR);
    gk89_obj_add_tags(&world, enemy_a, GK89_TAG0);
    gk89_obj_add_tags(&world, enemy_b, GK89_TAG1);

    gk89_filter_any(&filter);
    gk89_filter_family(&filter, FAMILY_ACTOR);
    gk89_filter_flag_all(&filter, GK89_FLAG_TRIGGER);

    if (gk89_query_hit_list_at(&world, player, GK89_FROM_INT(8), GK89_FROM_INT(0), &filter, &hits)) {
        printf("filter query hits=%d first=%d\n", hits.count, hits.ids[0]);
    }

    gk89_filter_tag_any(&filter, GK89_TAG1);
    if (gk89_query_hit_rect_list(&world, player,
                                 world.objects[enemy_b].rect,
                                 &filter, &hits)) {
        printf("tag query hits=%d first=%d\n", hits.count, hits.ids[0]);
    }

    return 0;
}
