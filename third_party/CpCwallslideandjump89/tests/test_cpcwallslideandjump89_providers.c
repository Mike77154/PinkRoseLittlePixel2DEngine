#include <stdio.h>
#include <string.h>
#include "cpcwallslideandjump89.h"

typedef struct provider_host {
    int ground;
    int left;
    int right;
    int hold_left;
    int hold_right;
    int press_jump;
    cpcwsj89_fixed vx;
    cpcwsj89_fixed vy;
    int facing;
    int wallslide;
    int collision_calls;
    int wall_calls;
    int input_calls;
    int movement_reads;
    int movement_writes;
} provider_host;

static int p_ground(void *user, const cpcwsj89_actor *actor)
{
    provider_host *h = (provider_host *)user;
    (void)actor;
    h->collision_calls++;
    return h->ground ? CPCWSJ89_PROVIDER_TRUE : CPCWSJ89_PROVIDER_FALSE;
}

static int p_left(void *user, const cpcwsj89_actor *actor)
{
    provider_host *h = (provider_host *)user;
    (void)actor;
    h->wall_calls++;
    return h->left ? CPCWSJ89_PROVIDER_TRUE : CPCWSJ89_PROVIDER_FALSE;
}

static int p_right_declines(void *user, const cpcwsj89_actor *actor)
{
    provider_host *h = (provider_host *)user;
    (void)actor;
    h->wall_calls++;
    return CPCWSJ89_PROVIDER_DECLINE;
}

static int legacy_right(void *user, const cpcwsj89_actor *actor)
{
    provider_host *h = (provider_host *)user;
    (void)actor;
    return h->right;
}

static int p_hold(void *user, const char *alias)
{
    provider_host *h = (provider_host *)user;
    h->input_calls++;
    if (strcmp(alias, "walkleft") == 0)
        return h->hold_left ? CPCWSJ89_PROVIDER_TRUE : CPCWSJ89_PROVIDER_FALSE;
    if (strcmp(alias, "walkright") == 0)
        return h->hold_right ? CPCWSJ89_PROVIDER_TRUE : CPCWSJ89_PROVIDER_FALSE;
    return CPCWSJ89_PROVIDER_DECLINE;
}

static int p_press(void *user, const char *alias)
{
    provider_host *h = (provider_host *)user;
    h->input_calls++;
    if (strcmp(alias, "jump") == 0)
        return h->press_jump ? CPCWSJ89_PROVIDER_TRUE : CPCWSJ89_PROVIDER_FALSE;
    return CPCWSJ89_PROVIDER_DECLINE;
}

static int p_read_velocity(void *user,
                           const cpcwsj89_actor *actor,
                           cpcwsj89_fixed *out_vx,
                           cpcwsj89_fixed *out_vy)
{
    provider_host *h = (provider_host *)user;
    (void)actor;
    h->movement_reads++;
    *out_vx = h->vx;
    *out_vy = h->vy;
    return CPCWSJ89_PROVIDER_HANDLED;
}

static int p_write_velocity(void *user,
                            cpcwsj89_actor *actor,
                            cpcwsj89_fixed vx,
                            cpcwsj89_fixed vy)
{
    provider_host *h = (provider_host *)user;
    (void)actor;
    h->movement_writes++;
    h->vx = vx;
    h->vy = vy;
    return CPCWSJ89_PROVIDER_HANDLED;
}

static int p_write_facing(void *user, cpcwsj89_actor *actor, int facing)
{
    provider_host *h = (provider_host *)user;
    (void)actor;
    h->facing = facing;
    return CPCWSJ89_PROVIDER_HANDLED;
}

static int p_write_wallslide(void *user,
                             cpcwsj89_actor *actor,
                             int is_wallsliding)
{
    provider_host *h = (provider_host *)user;
    (void)actor;
    h->wallslide = is_wallsliding;
    return CPCWSJ89_PROVIDER_HANDLED;
}

static int expect_true(int cond, const char *message)
{
    if (!cond) {
        printf("FAIL: %s\n", message);
        return 0;
    }
    return 1;
}

int main(void)
{
    cpcwsj89_context ctx;
    cpcwsj89_actor actor;
    cpcwsj89_collision_provider collision;
    cpcwsj89_wall_provider walls;
    cpcwsj89_input_provider input;
    cpcwsj89_movement_provider movement;
    provider_host host;
    int ok;
    int result;

    ok = 1;
    memset(&host, 0, sizeof(host));
    cpcwsj89_context_defaults(&ctx);
    cpcwsj89_actor_defaults(&actor);
    cpcwsj89_collision_provider_defaults(&collision);
    cpcwsj89_wall_provider_defaults(&walls);
    cpcwsj89_input_provider_defaults(&input);
    cpcwsj89_movement_provider_defaults(&movement);

    collision.user = &host;
    collision.query_ground = p_ground;
    walls.user = &host;
    walls.query_left_wall = p_left;
    walls.query_right_wall = p_right_declines;
    input.user = &host;
    input.query_hold_alias = p_hold;
    input.query_press_alias = p_press;
    movement.user = &host;
    movement.read_velocity = p_read_velocity;
    movement.write_velocity = p_write_velocity;
    movement.write_facing = p_write_facing;
    movement.write_wallslide_state = p_write_wallslide;

    cpcwsj89_set_collision_provider(&ctx, &collision);
    cpcwsj89_set_wall_provider(&ctx, &walls);
    cpcwsj89_set_input_provider(&ctx, &input);
    cpcwsj89_set_movement_provider(&ctx, &movement);

    /* The right-wall provider deliberately declines; this legacy callback
       proves per-operation fallback still works. */
    ctx.user = &host;
    ctx.probe_right_wall = legacy_right;

    host.left = 1;
    host.hold_left = 1;
    host.vy = CPCWSJ89_FX_FROM_INT(4);
    result = cpcwsj89_step(&ctx, &actor);
    ok &= expect_true((result & CPCWSJ89_RESULT_SLIDING) != 0,
                      "providers start wallslide");
    ok &= expect_true(host.vy == ctx.profile.wall_slide_speed,
                      "movement provider receives wallslide clamp");
    ok &= expect_true(host.wallslide == 1,
                      "movement provider receives wallslide state");
    ok &= expect_true(actor.is_wallsliding == 1,
                      "actor snapshot mirrors provider-owned state");

    host.press_jump = 1;
    host.vy = CPCWSJ89_FX_FROM_INT(4);
    result = cpcwsj89_step(&ctx, &actor);
    ok &= expect_true((result & CPCWSJ89_RESULT_JUMPED) != 0,
                      "providers perform walljump");
    ok &= expect_true(host.vx == ctx.profile.wall_jump_x,
                      "movement provider receives horizontal jump impulse");
    ok &= expect_true(host.vy == ctx.profile.wall_jump_y,
                      "movement provider receives vertical jump impulse");
    ok &= expect_true(host.facing == 1,
                      "movement provider receives facing");
    ok &= expect_true(host.wallslide == 0,
                      "movement provider receives wallslide clear");

    host.left = 0;
    host.right = 1;
    host.hold_left = 0;
    host.hold_right = 1;
    host.press_jump = 0;
    host.vy = CPCWSJ89_FX_FROM_INT(4);
    result = cpcwsj89_step(&ctx, &actor);
    ok &= expect_true((result & CPCWSJ89_RESULT_SLIDING) != 0,
                      "declined wall query falls back to legacy right-wall probe");

    ok &= expect_true(host.collision_calls > 0, "collision provider was used");
    ok &= expect_true(host.wall_calls > 0, "wall provider was used");
    ok &= expect_true(host.input_calls > 0, "input provider was used");
    ok &= expect_true(host.movement_reads > 0, "movement provider read was used");
    ok &= expect_true(host.movement_writes > 0, "movement provider write was used");

    if (!ok) return 1;
    printf("CpCwallslideandjump89 providers: PASS\n");
    return 0;
}
