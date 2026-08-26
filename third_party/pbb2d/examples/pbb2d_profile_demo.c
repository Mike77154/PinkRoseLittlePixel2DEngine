#include "2D_projectboltbullet_core.h"

#include <stdio.h>

#define PROJ_TYPE 1

static void setup_def(PBB2D_Context *ctx)
{
    PBB2D_ProjectileDef def;

    pbb2d_def_clear(&def);
    def.type_id = PROJ_TYPE;
    def.move_type = PBB2D_MOVE_LINEAR;
    def.speed = PBB2D_FP_FROM_INT(2);
    def.life = 10;
    def.shape = PBB2D_SHAPE_CIRCLE;
    def.radius = PBB2D_FP_FROM_INT(2);
    pbb2d_set_def(ctx, PROJ_TYPE, &def);
}

int main(void)
{
    PBB2D_Context ctx;
    PBB2D_Stats stats;
    int frame;

    pbb2d_context_init(&ctx, 0);
    setup_def(&ctx);

    pbb2d_spawn_type(&ctx, PROJ_TYPE, 1, 0, 0, 0, PBB2D_FP_ONE, 0);
    pbb2d_spawn_type(&ctx, PROJ_TYPE, 1, 0, 0, PBB2D_FP_FROM_INT(8), PBB2D_FP_ONE, 0);

    for (frame = 0; frame < 12; ++frame) {
        pbb2d_update(&ctx);
        pbb2d_get_stats(&ctx, &stats);
        printf("frame=%d active=%d updated=%d spawned=%d released=%d expired=%d events=%d\n",
               stats.frame,
               stats.active_count,
               stats.frame_updated_count,
               stats.frame_spawn_count,
               stats.frame_release_count,
               stats.frame_expired_count,
               stats.event_count);
    }

    return 0;
}
