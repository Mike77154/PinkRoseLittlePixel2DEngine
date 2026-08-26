#include "2D_projectboltbullet_core.h"
#include <stdio.h>

#define PROJ 1
#define PROJ_ALT 2

static int setup_def(PBB2D_Context *ctx, int type_id, int flags)
{
    PBB2D_ProjectileDef d;

    pbb2d_def_clear(&d);
    d.type_id = type_id;
    d.move_type = PBB2D_MOVE_LINEAR;
    d.speed = PBB2D_FP_ONE;
    d.life = 100;
    d.flags = flags;
    d.shape = PBB2D_SHAPE_CIRCLE;
    d.radius = PBB2D_FP_FROM_INT(2);
    d.tag_mask = PBB2D_TAG_0 | PBB2D_TAG_2;
    d.collision_category = PBB2D_COLLISION_CATEGORY_PROJECTILE;
    d.collision_mask = PBB2D_COLLISION_CATEGORY_HURTBOX | PBB2D_COLLISION_CATEGORY_WORLD;
    d.layer_mask = 4;
    d.on_world = PBB2D_RESPONSE_DESTROY;
    d.on_object = PBB2D_RESPONSE_DESTROY;
    d.on_life = PBB2D_RESPONSE_DESTROY;
    return pbb2d_set_def(ctx, type_id, &d);
}

static void make_spawn_desc(PBB2D_Context *ctx, PBB2D_SpawnDesc *desc, int type_id, int owner_id, int x_int)
{
    const PBB2D_ProjectileDef *def;

    def = pbb2d_get_def(ctx, type_id);
    pbb2d_spawn_clear(desc);
    if (def != 0) {
        desc->def = *def;
    }
    desc->type_id = type_id;
    desc->owner_id = owner_id;
    desc->has_pos = 1;
    desc->x = PBB2D_FP_FROM_INT(x_int);
    desc->y = 0;
    desc->has_dir = 1;
    desc->dir_x = PBB2D_FP_ONE;
    desc->dir_y = 0;
}

typedef struct DrawCount {
    int count;
    int bad;
} DrawCount;

static int draw_counter(void *user, const PBB2D_DrawItem *item)
{
    DrawCount *dc;

    dc = (DrawCount *)user;
    dc->count++;
    if (item == 0 || (item->tag_mask & PBB2D_TAG_2) == 0 || item->projectile_type != PROJ) {
        dc->bad = 1;
    }
    return 1;
}

static int test_batch_tags_draw_and_type_stats(void)
{
    PBB2D_Context ctx;
    PBB2D_SpawnDesc descs[3];
    PBB2D_Projectile *outs[3];
    PBB2D_DrawItem draw[4];
    PBB2D_TypeStats ts;
    DrawCount dc;
    int made;

    pbb2d_context_init(&ctx, 0);
    if (!setup_def(&ctx, PROJ, 0)) {
        printf("v04 setup failed\n");
        return 0;
    }
    make_spawn_desc(&ctx, &descs[0], PROJ, 10, 0);
    make_spawn_desc(&ctx, &descs[1], PROJ, 10, 8);
    make_spawn_desc(&ctx, &descs[2], PROJ, 11, 16);
    made = pbb2d_spawn_batch(&ctx, descs, 3, outs);
    if (made != 3 || outs[0] == 0 || outs[1] == 0 || outs[2] == 0) {
        printf("batch spawn failed\n");
        return 0;
    }
    if (pbb2d_count_by_tag(&ctx, PBB2D_TAG_0) != 3) {
        printf("tag count failed\n");
        return 0;
    }
    if (pbb2d_count_by_category(&ctx, PBB2D_COLLISION_CATEGORY_PROJECTILE) != 3) {
        printf("category count failed\n");
        return 0;
    }
    if (!pbb2d_projectile_can_hit_category(outs[0], PBB2D_COLLISION_CATEGORY_HURTBOX)) {
        printf("category mask failed\n");
        return 0;
    }
    pbb2d_projectile_clear_tags(&ctx, outs[0], PBB2D_TAG_0);
    if (pbb2d_count_by_tag(&ctx, PBB2D_TAG_0) != 2) {
        printf("tag clear failed\n");
        return 0;
    }
    pbb2d_projectile_set_tags(&ctx, outs[0], PBB2D_TAG_1);
    if (pbb2d_count_by_tag(&ctx, PBB2D_TAG_1) != 1) {
        printf("tag set failed\n");
        return 0;
    }
    if (pbb2d_collect_draw_items(&ctx, draw, 4, 4, PBB2D_TAG_2) != 3) {
        printf("draw collect count failed\n");
        return 0;
    }
    if (draw[0].projectile_type != PROJ || draw[0].radius <= 0) {
        printf("draw collect payload failed\n");
        return 0;
    }
    pbb2d_memzero(&dc, sizeof(dc));
    if (pbb2d_for_each_draw(&ctx, draw_counter, &dc, 4, PBB2D_TAG_2) != 3 || dc.count != 3 || dc.bad) {
        printf("draw iterator failed\n");
        return 0;
    }
    if (!pbb2d_get_type_stats(&ctx, PROJ, &ts) || ts.active_count != 3 || ts.total_spawn_count != 3) {
        printf("type spawn stats failed\n");
        return 0;
    }
    if (pbb2d_kill_by_tag(&ctx, PBB2D_TAG_2, PBB2D_RELEASE_KILL) != 3 || pbb2d_count_active(&ctx) != 0) {
        printf("kill by tag failed\n");
        return 0;
    }
    if (!pbb2d_get_type_stats(&ctx, PROJ, &ts) || ts.active_count != 0 || ts.total_release_count != 3) {
        printf("type release stats failed\n");
        return 0;
    }
    return 1;
}

static int test_event_severity_filter(void)
{
    PBB2D_Context ctx;
    PBB2D_Stats stats;
    PBB2D_Event ev;
    PBB2D_Projectile *p;

    pbb2d_context_init(&ctx, 0);
    if (!setup_def(&ctx, PROJ, 0)) {
        printf("severity setup failed\n");
        return 0;
    }
    pbb2d_clear_events(&ctx);
    pbb2d_set_event_min_severity(&ctx, PBB2D_EVENT_SEVERITY_CRITICAL);
    p = pbb2d_spawn_type(&ctx, PROJ, 1, 0, 0, 0, PBB2D_FP_ONE, 0);
    if (p == 0) {
        printf("severity spawn failed\n");
        return 0;
    }
    if (pbb2d_event_count(&ctx) != 0) {
        printf("severity queue filter failed\n");
        return 0;
    }
    pbb2d_get_stats(&ctx, &stats);
    if (stats.event_dropped_by_severity_count <= 0 || stats.event_min_severity != PBB2D_EVENT_SEVERITY_CRITICAL) {
        printf("severity stats failed\n");
        return 0;
    }
    pbb2d_set_event_min_severity(&ctx, PBB2D_EVENT_SEVERITY_INFO);
    p = pbb2d_spawn_type(&ctx, PROJ, 1, 0, 0, 0, PBB2D_FP_ONE, 0);
    if (p == 0 || pbb2d_event_count(&ctx) != 1) {
        printf("severity info enqueue failed\n");
        return 0;
    }
    if (!pbb2d_poll_event(&ctx, &ev) || ev.type != PBB2D_EVENT_SPAWN || ev.severity != PBB2D_EVENT_SEVERITY_INFO || (ev.tag_mask & PBB2D_TAG_0) == 0) {
        printf("severity event payload failed\n");
        return 0;
    }
    return 1;
}

typedef struct BroadphaseUser {
    int world_calls;
    int object_calls;
    int bad;
} BroadphaseUser;

static int bp_trace_world(void *user, const PBB2D_Projectile *p, const PBB2D_BroadphaseQuery *query, PBB2D_BroadphaseHit *hit)
{
    BroadphaseUser *bp;

    bp = (BroadphaseUser *)user;
    bp->world_calls++;
    if (p == 0 || query == 0 || hit == 0) {
        bp->bad = 1;
        return 0;
    }
    if (query->category_bits != PBB2D_COLLISION_CATEGORY_PROJECTILE || (query->mask_bits & PBB2D_COLLISION_CATEGORY_WORLD) == 0) {
        bp->bad = 1;
    }
    if (query->swept_aabb.min_x > query->swept_aabb.max_x || query->swept_aabb.min_y > query->swept_aabb.max_y) {
        bp->bad = 1;
    }
    hit->material = 3;
    hit->category_bits = PBB2D_COLLISION_CATEGORY_WORLD;
    hit->layer_bits = query->layer_mask;
    hit->x = query->to_x;
    hit->y = query->to_y;
    hit->normal_x = -PBB2D_FP_ONE;
    hit->normal_y = 0;
    return 1;
}

static int bp_query_object(void *user, const PBB2D_Projectile *p, const PBB2D_BroadphaseQuery *query, PBB2D_BroadphaseHit *hit)
{
    BroadphaseUser *bp;

    bp = (BroadphaseUser *)user;
    bp->object_calls++;
    if (p == 0 || query == 0 || hit == 0) {
        bp->bad = 1;
        return 0;
    }
    if ((query->mask_bits & PBB2D_COLLISION_CATEGORY_HURTBOX) == 0 || query->ignore_count < 0) {
        bp->bad = 1;
    }
    hit->object_id = 77;
    hit->object_type = 8;
    hit->team = 2;
    hit->category_bits = PBB2D_COLLISION_CATEGORY_HURTBOX;
    hit->layer_bits = query->layer_mask;
    hit->tag_mask = PBB2D_TAG_5;
    hit->x = query->to_x;
    hit->y = query->to_y;
    hit->normal_x = -PBB2D_FP_ONE;
    hit->normal_y = 0;
    return 1;
}

static int test_broadphase_adapter(void)
{
    PBB2D_Context ctx;
    PBB2D_Hooks hooks;
    BroadphaseUser bp;
    PBB2D_Projectile *p;
    PBB2D_Stats stats;

    pbb2d_memzero(&hooks, sizeof(hooks));
    pbb2d_memzero(&bp, sizeof(bp));
    hooks.user = &bp;
    hooks.broadphase.trace_world = bp_trace_world;
    pbb2d_context_init(&ctx, &hooks);
    if (!setup_def(&ctx, PROJ, PBB2D_FLAG_HIT_WORLD)) {
        printf("broadphase world setup failed\n");
        return 0;
    }
    p = pbb2d_spawn_type(&ctx, PROJ, 1, 0, 0, 0, PBB2D_FP_ONE, 0);
    if (p == 0) {
        printf("broadphase world spawn failed\n");
        return 0;
    }
    pbb2d_update(&ctx);
    pbb2d_get_stats(&ctx, &stats);
    if (bp.world_calls != 1 || bp.bad || pbb2d_count_active(&ctx) != 0 || stats.frame_world_hit_count != 1) {
        printf("broadphase world failed\n");
        return 0;
    }

    pbb2d_memzero(&hooks, sizeof(hooks));
    pbb2d_memzero(&bp, sizeof(bp));
    hooks.user = &bp;
    hooks.broadphase.query_object = bp_query_object;
    pbb2d_context_init(&ctx, &hooks);
    if (!setup_def(&ctx, PROJ, PBB2D_FLAG_HIT_OBJECTS)) {
        printf("broadphase object setup failed\n");
        return 0;
    }
    p = pbb2d_spawn_type(&ctx, PROJ, 1, 0, 0, 0, PBB2D_FP_ONE, 0);
    if (p == 0) {
        printf("broadphase object spawn failed\n");
        return 0;
    }
    pbb2d_update(&ctx);
    pbb2d_get_stats(&ctx, &stats);
    if (bp.object_calls != 1 || bp.bad || pbb2d_count_active(&ctx) != 0 || stats.frame_object_hit_count != 1) {
        printf("broadphase object failed\n");
        return 0;
    }
    return 1;
}

static int test_weapon_all_or_nothing(void)
{
    PBB2D_Context ctx;
    PBB2D_WeaponSystem ws;
    PBB2D_Weapon *w;
    PBB2D_Projectile *first;
    int made;

    pbb2d_context_init(&ctx, 0);
    pbb2d_weapon_system_init(&ws);
    if (!setup_def(&ctx, PROJ, 0)) {
        printf("weapon setup failed\n");
        return 0;
    }
    w = pbb2d_weapon_get(&ws, 0);
    pbb2d_weapon_clear(w);
    w->id = 44;
    w->owner_id = 9;
    w->fire_mode = PBB2D_WEAPON_FIRE_SHOTGUN;
    w->shot_count = 4;
    w->max_active = 3;
    w->level_count = 1;
    w->levels[0].threshold = 0;
    w->levels[0].projectile_type = PROJ;
    w->flags = PBB2D_WEAPON_REQUIRE_FULL_VOLLEY;
    first = 0;
    made = pbb2d_weapon_fire_many(&ws, &ctx, 0, 0, 0, PBB2D_FP_ONE, 0, &first);
    if (made != 0 || first != 0 || pbb2d_count_active(&ctx) != 0 || pbb2d_weapon_get_last_fail(w) != PBB2D_WEAPON_FAIL_MAX_ACTIVE) {
        printf("weapon full volley failed\n");
        return 0;
    }
    w->flags = 0;
    made = pbb2d_weapon_fire_many(&ws, &ctx, 0, 0, 0, PBB2D_FP_ONE, 0, &first);
    if (made != 3 || first == 0 || pbb2d_count_active(&ctx) != 3 || pbb2d_weapon_get_last_fail(w) != PBB2D_WEAPON_FAIL_NONE) {
        printf("weapon partial volley failed\n");
        return 0;
    }
    return 1;
}

static int test_spiral_real(void)
{
    PBB2D_Context ctx;
    const PBB2D_Projectile *p0;
    const PBB2D_Projectile *p1;
    const PBB2D_Projectile *p2;
    const PBB2D_Projectile *p3;
    int made;

    pbb2d_context_init(&ctx, 0);
    if (!setup_def(&ctx, PROJ, 0)) {
        printf("spiral setup failed\n");
        return 0;
    }
    made = pbb2d_emitter_fire_spiral(&ctx, PROJ, 1, 0, 0, 0, 4, 0, 0, 16, PBB2D_FP_ONE);
    if (made != 4 || pbb2d_count_active(&ctx) != 4) {
        printf("spiral spawn failed\n");
        return 0;
    }
    p0 = pbb2d_get_active_const(&ctx, 0);
    p1 = pbb2d_get_active_const(&ctx, 1);
    p2 = pbb2d_get_active_const(&ctx, 2);
    p3 = pbb2d_get_active_const(&ctx, 3);
    if (p0 == 0 || p1 == 0 || p2 == 0 || p3 == 0) {
        printf("spiral active fetch failed\n");
        return 0;
    }
    if (p0->phase != 0 || p1->phase != 16 || p2->phase != 48 || p3->phase != 96) {
        printf("spiral phase failed: %d %d %d %d\n", p0->phase, p1->phase, p2->phase, p3->phase);
        return 0;
    }
    return 1;
}

int main(void)
{
    if (!test_batch_tags_draw_and_type_stats()) {
        return 1;
    }
    if (!test_event_severity_filter()) {
        return 1;
    }
    if (!test_broadphase_adapter()) {
        return 1;
    }
    if (!test_weapon_all_or_nothing()) {
        return 1;
    }
    if (!test_spiral_real()) {
        return 1;
    }
    printf("core v04 test ok\n");
    return 0;
}
