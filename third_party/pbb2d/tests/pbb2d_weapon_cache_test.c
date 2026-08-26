#include "2D_projectboltbullet_core.h"
#include <stdio.h>

#define PROJ 1
#define OWNER 7

int main(void)
{
    PBB2D_Context ctx;
    PBB2D_WeaponSystem ws;
    PBB2D_Weapon *w;
    PBB2D_ProjectileDef d;
    PBB2D_Projectile *p;

    pbb2d_context_init(&ctx, 0);
    pbb2d_def_clear(&d);
    d.type_id = PROJ;
    d.move_type = PBB2D_MOVE_LINEAR;
    d.speed = PBB2D_FP_ONE;
    d.life = 100;
    d.flags = 0;
    if (!pbb2d_set_def(&ctx, PROJ, &d)) {
        return 1;
    }

    pbb2d_weapon_system_init(&ws);
    w = pbb2d_weapon_get(&ws, 0);
    pbb2d_weapon_clear(w);
    w->owner_id = OWNER;
    w->max_active = 1;
    w->cooldown = 0;
    w->level_count = 1;
    w->levels[0].threshold = 0;
    w->levels[0].projectile_type = PROJ;

    p = pbb2d_weapon_fire(&ws, &ctx, 0, 0, 0, PBB2D_FP_ONE, 0);
    if (p == 0 || p->weapon_slot != 0) {
        printf("first fire failed\n");
        return 1;
    }
    if (pbb2d_weapon_fire(&ws, &ctx, 0, 0, 0, PBB2D_FP_ONE, 0) != 0) {
        printf("max active failed\n");
        return 1;
    }
    pbb2d_release(&ctx, p, PBB2D_RELEASE_REQUEST);
    if (pbb2d_weapon_fire(&ws, &ctx, 0, 0, 0, PBB2D_FP_ONE, 0) == 0) {
        printf("cache resync failed\n");
        return 1;
    }
    printf("weapon cache test ok\n");
    return 0;
}
