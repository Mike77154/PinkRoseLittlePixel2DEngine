#include "2D_projectboltbullet_core.h"
#include <stdio.h>

#define PROJ 1
#define OWNER 123

static int setup_def(PBB2D_Context *ctx)
{
    PBB2D_ProjectileDef d;

    pbb2d_def_clear(&d);
    d.type_id = PROJ;
    d.move_type = PBB2D_MOVE_LINEAR;
    d.speed = 0;
    d.life = -1;
    d.flags = 0;
    return pbb2d_set_def(ctx, PROJ, &d);
}

int main(void)
{
    PBB2D_Context ctx;
    PBB2D_Projectile *p;
    int i;
    int released;
    int spawned;

    pbb2d_context_init(&ctx, 0);
    if (!setup_def(&ctx)) {
        printf("stress setup failed\n");
        return 1;
    }
    spawned = 0;
    for (i = 0; i < PBB2D_MAX_PROJECTILES; ++i) {
        p = pbb2d_spawn_type(&ctx, PROJ, OWNER, 0, PBB2D_FP_FROM_INT(i), 0, PBB2D_FP_ONE, 0);
        if (p == 0) {
            printf("stress fill failed at %d\n", i);
            return 1;
        }
        spawned++;
    }
    if (spawned != PBB2D_MAX_PROJECTILES || pbb2d_count_active(&ctx) != PBB2D_MAX_PROJECTILES) {
        printf("stress fill count failed\n");
        return 1;
    }
    if (pbb2d_spawn_type(&ctx, PROJ, OWNER, 0, 0, 0, PBB2D_FP_ONE, 0) != 0) {
        printf("stress full pool failed\n");
        return 1;
    }
    released = 0;
    for (i = 0; i < PBB2D_MAX_PROJECTILES; i += 2) {
        if (ctx.items[i].active) {
            pbb2d_release(&ctx, &ctx.items[i], PBB2D_RELEASE_REQUEST);
            released++;
        }
    }
    if (pbb2d_count_active(&ctx) != PBB2D_MAX_PROJECTILES - released) {
        printf("stress release count failed\n");
        return 1;
    }
    for (i = 0; i < released; ++i) {
        p = pbb2d_spawn_type(&ctx, PROJ, OWNER, 0, 0, 0, PBB2D_FP_ONE, 0);
        if (p == 0) {
            printf("stress refill failed\n");
            return 1;
        }
    }
    if (pbb2d_count_active(&ctx) != PBB2D_MAX_PROJECTILES) {
        printf("stress refill count failed\n");
        return 1;
    }
    if (pbb2d_kill_by_owner(&ctx, OWNER, PBB2D_RELEASE_KILL) != PBB2D_MAX_PROJECTILES) {
        printf("stress kill owner failed\n");
        return 1;
    }
    if (pbb2d_count_active(&ctx) != 0) {
        printf("stress final active failed\n");
        return 1;
    }
    printf("stress test ok\n");
    return 0;
}
