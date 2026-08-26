#include "2D_projectboltbullet_core.h"
#include <stdio.h>
#include <string.h>

#define PROJ 1

typedef struct TestHooks {
    int hit_once;
    int releases;
    int events;
} TestHooks;

static int trace_world_once(void *user, const PBB2D_Projectile *p, pbb2d_fp from_x, pbb2d_fp from_y, pbb2d_fp to_x, pbb2d_fp to_y, PBB2D_WorldHit *hit)
{
    TestHooks *h;

    (void)p;
    (void)from_x;
    (void)from_y;
    h = (TestHooks *)user;
    if (h->hit_once) {
        return 0;
    }
    h->hit_once = 1;
    hit->x = to_x;
    hit->y = to_y;
    hit->normal_x = -PBB2D_FP_ONE;
    hit->normal_y = 0;
    return 1;
}

static void on_release_count(void *user, const PBB2D_Projectile *p, int reason)
{
    TestHooks *h;

    (void)p;
    (void)reason;
    h = (TestHooks *)user;
    h->releases++;
}

static void on_event_count(void *user, const PBB2D_Event *event)
{
    TestHooks *h;

    (void)event;
    h = (TestHooks *)user;
    h->events++;
}

static int setup_def(PBB2D_Context *ctx)
{
    PBB2D_ProjectileDef d;

    pbb2d_def_clear(&d);
    d.type_id = PROJ;
    d.move_type = PBB2D_MOVE_LINEAR;
    d.speed = PBB2D_FP_FROM_INT(4);
    d.life = -1;
    d.flags = PBB2D_FLAG_HIT_WORLD;
    d.on_world = PBB2D_RESPONSE_BOUNCE;
    d.bounce_count = 1;
    d.shape = PBB2D_SHAPE_CIRCLE;
    d.radius = PBB2D_FP_FROM_INT(3);
    return pbb2d_set_def(ctx, PROJ, &d);
}

int main(void)
{
    PBB2D_Context ctx;
    PBB2D_Hooks hooks;
    TestHooks user;
    PBB2D_Projectile *a;
    PBB2D_Projectile *b;
    PBB2D_Projectile *c;
    PBB2D_Stats stats;
    PBB2D_Event ev;
    pbb2d_fp min_x;
    pbb2d_fp min_y;
    pbb2d_fp max_x;
    pbb2d_fp max_y;
    int saw_bounce;
    int i;

    memset(&hooks, 0, sizeof(hooks));
    memset(&user, 0, sizeof(user));
    hooks.user = &user;
    hooks.trace_world = trace_world_once;
    hooks.on_release = on_release_count;
    hooks.on_event = on_event_count;
    pbb2d_context_init(&ctx, &hooks);
    if (!setup_def(&ctx)) {
        printf("core v03 setup failed\n");
        return 1;
    }

    a = pbb2d_spawn_type(&ctx, PROJ, 10, 0, 0, 0, PBB2D_FP_ONE, 0);
    b = pbb2d_spawn_type(&ctx, PROJ, 10, 0, PBB2D_FP_FROM_INT(8), 0, PBB2D_FP_ONE, 0);
    c = pbb2d_spawn_type(&ctx, PROJ, 20, 0, PBB2D_FP_FROM_INT(16), 0, PBB2D_FP_ONE, 0);
    if (a == 0 || b == 0 || c == 0) {
        printf("core v03 spawn failed\n");
        return 1;
    }
    if (a->slot_index < 0 || b->slot_index < 0 || c->slot_index < 0) {
        printf("slot metadata failed\n");
        return 1;
    }
    if (pbb2d_count_by_owner(&ctx, 10) != 2) {
        printf("owner count failed\n");
        return 1;
    }
    if (pbb2d_count_by_type(&ctx, PROJ) != 3) {
        printf("type count failed\n");
        return 1;
    }
    if (pbb2d_count_by_owner_type(&ctx, 10, PROJ) != 2) {
        printf("owner/type count failed\n");
        return 1;
    }
    if (pbb2d_count_by_team_type(&ctx, 0, PROJ) != 3) {
        printf("team/type count failed\n");
        return 1;
    }
    pbb2d_release(&ctx, b, PBB2D_RELEASE_REQUEST);
    if (pbb2d_count_active(&ctx) != 2) {
        printf("release active count failed\n");
        return 1;
    }
    if (pbb2d_kill_in_radius(&ctx, 0, 0, PBB2D_FP_FROM_INT(4), PBB2D_RELEASE_KILL) != 1) {
        printf("kill radius failed\n");
        return 1;
    }
    if (pbb2d_count_active(&ctx) != 1) {
        printf("kill count failed\n");
        return 1;
    }

    pbb2d_projectile_get_aabb(c, &min_x, &min_y, &max_x, &max_y);
    if (min_x >= max_x || min_y >= max_y) {
        printf("aabb helper failed\n");
        return 1;
    }

    pbb2d_clear_events(&ctx);
    pbb2d_update(&ctx);
    pbb2d_get_stats(&ctx, &stats);
    if (stats.frame_world_hit_count != 1 || stats.frame_bounce_count != 1) {
        printf("stats bounce failed: wh=%d b=%d\n", stats.frame_world_hit_count, stats.frame_bounce_count);
        return 1;
    }
    if (c->vx >= 0) {
        printf("reflect failed\n");
        return 1;
    }
    saw_bounce = 0;
    for (i = 0; i < pbb2d_event_count(&ctx); ++i) {
        if (pbb2d_peek_event(&ctx, i, &ev) && ev.type == PBB2D_EVENT_BOUNCE) {
            saw_bounce = 1;
        }
    }
    if (!saw_bounce || user.events <= 0) {
        printf("event queue failed\n");
        return 1;
    }
    if (pbb2d_kill_by_team_type(&ctx, 0, PROJ, PBB2D_RELEASE_KILL) != 1) {
        printf("kill team/type failed\n");
        return 1;
    }
    if (pbb2d_count_active(&ctx) != 0) {
        printf("kill team/type active count failed\n");
        return 1;
    }
    c = pbb2d_spawn_type(&ctx, PROJ, 30, 0, 0, 0, PBB2D_FP_ONE, 0);
    if (c == 0) {
        printf("respawn for kill type failed\n");
        return 1;
    }
    if (pbb2d_kill_by_type(&ctx, PROJ, PBB2D_RELEASE_KILL) != 1) {
        printf("kill type failed\n");
        return 1;
    }

    printf("core v03 test ok\n");
    return 0;
}
