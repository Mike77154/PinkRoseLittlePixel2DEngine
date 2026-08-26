#include "2D_projectboltbullet_core.h"

#include <stdio.h>
#include <string.h>

#define DEMO_OWNER_ID 10
#define PROJ_LEMON 1

static int demo_get_anchor(void *user, int object_id, int socket_id, pbb2d_fp *x, pbb2d_fp *y, int *face_x, int *face_y)
{
    (void)user;
    (void)socket_id;
    if (object_id != DEMO_OWNER_ID) {
        return 0;
    }
    *x = PBB2D_FP_FROM_INT(16);
    *y = PBB2D_FP_FROM_INT(32);
    *face_x = 1;
    *face_y = 0;
    return 1;
}

static void demo_setup_lemon(PBB2D_Context *core)
{
    PBB2D_ProjectileDef lemon;

    pbb2d_def_clear(&lemon);
    lemon.type_id = PROJ_LEMON;
    lemon.move_type = PBB2D_MOVE_LINEAR;
    lemon.speed = PBB2D_FP_FROM_INT(6);
    lemon.damage = 1;
    lemon.life = 80;
    lemon.w = PBB2D_FP_FROM_INT(8);
    lemon.h = PBB2D_FP_FROM_INT(8);
    lemon.on_world = PBB2D_RESPONSE_DESTROY;
    lemon.on_object = PBB2D_RESPONSE_DESTROY;
    lemon.flags = 0;
    pbb2d_set_def(core, PROJ_LEMON, &lemon);
}

int main(void)
{
    PBB2D_Context core;
    PBB2D_Hooks hooks;
    PBB2D_SpawnDesc desc;
    PBB2D_Projectile *p;
    int i;

    memset(&hooks, 0, sizeof(PBB2D_Hooks));
    hooks.get_anchor = demo_get_anchor;
    pbb2d_context_init(&core, &hooks);
    demo_setup_lemon(&core);

    pbb2d_spawn_clear(&desc);
    desc.def = *pbb2d_get_def(&core, PROJ_LEMON);
    desc.type_id = PROJ_LEMON;
    desc.owner_id = DEMO_OWNER_ID;
    desc.has_pos = 0;
    desc.has_dir = 0;

    p = pbb2d_spawn(&core, &desc);
    if (p == 0) {
        printf("spawn failed\n");
        return 1;
    }

    for (i = 0; i < 10; ++i) {
        pbb2d_update(&core);
        printf("frame %d: x=%d y=%d active=%d\n", i + 1, PBB2D_FP_TO_INT(p->x), PBB2D_FP_TO_INT(p->y), p->active);
    }

    return 0;
}
