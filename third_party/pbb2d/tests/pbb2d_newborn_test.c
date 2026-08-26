#include "2D_projectboltbullet_core.h"
#include <stdio.h>
#include <string.h>

#define PROJ_PARENT 1
#define PROJ_CHILD 2

static void setup(PBB2D_Context *ctx)
{
    PBB2D_ProjectileDef d;

    pbb2d_def_clear(&d);
    d.type_id = PROJ_CHILD;
    d.move_type = PBB2D_MOVE_LINEAR;
    d.speed = PBB2D_FP_FROM_INT(6);
    d.life = 10;
    d.flags = 0;
    pbb2d_set_def(ctx, PROJ_CHILD, &d);

    pbb2d_def_clear(&d);
    d.type_id = PROJ_PARENT;
    d.move_type = PBB2D_MOVE_NONE;
    d.life = 1;
    d.on_life = PBB2D_RESPONSE_SPLIT;
    d.child_type = PROJ_CHILD;
    d.child_count = 1;
    d.child_speed = PBB2D_FP_FROM_INT(6);
    d.flags = 0;
    pbb2d_set_def(ctx, PROJ_PARENT, &d);
}

int main(void)
{
    PBB2D_Context ctx;
    PBB2D_Projectile *child;
    int ok;

    pbb2d_context_init(&ctx, 0);
    setup(&ctx);
    pbb2d_spawn_type(&ctx, PROJ_PARENT, 1, 0, 0, 0, PBB2D_FP_ONE, 0);
    pbb2d_update(&ctx);
    child = pbb2d_get_active(&ctx, 0);
    ok = child != 0 && child->type_id == PROJ_CHILD && PBB2D_FP_TO_INT(child->x) == 0;
    pbb2d_update(&ctx);
    ok = ok && child->active && PBB2D_FP_TO_INT(child->x) == 6;
    if (!ok) {
        printf("newborn test failed\n");
        return 1;
    }
    printf("newborn test ok\n");
    return 0;
}
