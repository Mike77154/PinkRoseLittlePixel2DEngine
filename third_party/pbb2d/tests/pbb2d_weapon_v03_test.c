#include "2D_projectboltbullet_core.h"
#include <stdio.h>

#define PROJ 1
#define OWNER 77

static int setup_def(PBB2D_Context *ctx)
{
    PBB2D_ProjectileDef d;

    pbb2d_def_clear(&d);
    d.type_id = PROJ;
    d.move_type = PBB2D_MOVE_LINEAR;
    d.speed = PBB2D_FP_ONE;
    d.life = 100;
    d.flags = 0;
    return pbb2d_set_def(ctx, PROJ, &d);
}

static void setup_weapon(PBB2D_Weapon *w)
{
    pbb2d_weapon_clear(w);
    w->owner_id = OWNER;
    w->level_count = 1;
    w->levels[0].threshold = 0;
    w->levels[0].projectile_type = PROJ;
}

int main(void)
{
    PBB2D_Context ctx;
    PBB2D_WeaponSystem ws;
    PBB2D_Weapon *w;
    PBB2D_Projectile *first;
    int made;

    pbb2d_context_init(&ctx, 0);
    if (!setup_def(&ctx)) {
        printf("weapon v03 setup failed\n");
        return 1;
    }
    pbb2d_weapon_system_init(&ws);
    w = pbb2d_weapon_get(&ws, 0);
    setup_weapon(w);
    w->fire_mode = PBB2D_WEAPON_FIRE_SHOTGUN;
    w->shot_count = 3;
    w->spread_step = PBB2D_FP_ONE / 8;
    made = pbb2d_weapon_fire_many(&ws, &ctx, 0, 0, 0, PBB2D_FP_ONE, 0, &first);
    if (made != 3 || first == 0 || pbb2d_count_active(&ctx) != 3) {
        printf("shotgun fire failed\n");
        return 1;
    }

    w = pbb2d_weapon_get(&ws, 1);
    setup_weapon(w);
    w->clip_size = 2;
    w->clip = -1;
    if (pbb2d_weapon_fire(&ws, &ctx, 1, 0, 0, PBB2D_FP_ONE, 0) == 0) {
        printf("clip first fire failed\n");
        return 1;
    }
    if (w->clip != 1) {
        printf("clip decrement one failed\n");
        return 1;
    }
    if (pbb2d_weapon_fire(&ws, &ctx, 1, 0, 0, PBB2D_FP_ONE, 0) == 0) {
        printf("clip second fire failed\n");
        return 1;
    }
    if (w->clip != 0) {
        printf("clip decrement two failed\n");
        return 1;
    }
    if (pbb2d_weapon_fire(&ws, &ctx, 1, 0, 0, PBB2D_FP_ONE, 0) != 0) {
        printf("clip empty failed\n");
        return 1;
    }
    if (pbb2d_weapon_get_last_fail(w) != PBB2D_WEAPON_FAIL_CLIP_EMPTY) {
        printf("clip fail reason failed\n");
        return 1;
    }

    w = pbb2d_weapon_get(&ws, 2);
    setup_weapon(w);
    w->heat_max = 2;
    w->heat_per_shot = 2;
    w->heat_cool_rate = 1;
    if (pbb2d_weapon_fire(&ws, &ctx, 2, 0, 0, PBB2D_FP_ONE, 0) == 0) {
        printf("heat first fire failed\n");
        return 1;
    }
    if (pbb2d_weapon_fire(&ws, &ctx, 2, 0, 0, PBB2D_FP_ONE, 0) != 0) {
        printf("overheat block failed\n");
        return 1;
    }
    if (pbb2d_weapon_get_last_fail(w) != PBB2D_WEAPON_FAIL_OVERHEAT) {
        printf("overheat reason failed\n");
        return 1;
    }
    pbb2d_weapon_tick(&ws);
    pbb2d_weapon_tick(&ws);
    if (w->overheat) {
        printf("heat cooldown failed\n");
        return 1;
    }

    printf("weapon v03 test ok\n");
    return 0;
}
