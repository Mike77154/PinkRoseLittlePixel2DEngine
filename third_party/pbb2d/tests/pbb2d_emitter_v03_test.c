#include "2D_projectboltbullet_core.h"
#include <stdio.h>

#define PROJ 1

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

int main(void)
{
    PBB2D_Context ctx;
    PBB2D_Emitter e;
    int made;

    pbb2d_context_init(&ctx, 0);
    if (!setup_def(&ctx)) {
        printf("emitter v03 setup failed\n");
        return 1;
    }
    made = pbb2d_emitter_fire_aimed_spread(&ctx, PROJ, 1, 0, 0, 0, PBB2D_FP_FROM_INT(16), 0, 5, 8, PBB2D_FP_FROM_INT(2));
    if (made != 5 || pbb2d_count_active(&ctx) != 5) {
        printf("aimed spread failed\n");
        return 1;
    }
    made = pbb2d_emitter_fire_wave(&ctx, PROJ, 1, 0, 0, 0, PBB2D_FP_ONE, 0, 4, PBB2D_FP_FROM_INT(8), PBB2D_FP_FROM_INT(3), 0, 16, 0);
    if (made != 4 || pbb2d_count_active(&ctx) != 9) {
        printf("wave failed\n");
        return 1;
    }

    pbb2d_emitter_clear(&e);
    e.pattern = PBB2D_EMITTER_SPIRAL;
    e.type_id = PROJ;
    e.owner_id = 1;
    e.count = 3;
    e.phase_step = 16;
    e.phase_advance = 7;
    e.interval = 0;
    e.max_salvos = 2;
    if (pbb2d_emitter_update(&e, &ctx) != 3) {
        printf("sequencer salvo one failed\n");
        return 1;
    }
    if (pbb2d_emitter_update(&e, &ctx) != 3) {
        printf("sequencer salvo two failed\n");
        return 1;
    }
    if (pbb2d_emitter_update(&e, &ctx) != 0 || e.used) {
        printf("sequencer stop failed\n");
        return 1;
    }

    printf("emitter v03 test ok\n");
    return 0;
}
