#include <stdio.h>
#include <string.h>
#include "cpcwallslideandjump89.h"

typedef struct test_host {
    int floor;
    int left;
    int right;
    int hold_left;
    int hold_right;
    int press_jump;
} test_host;

static int test_floor(void *user, const cpcwsj89_actor *actor)
{
    test_host *host;
    (void)actor;
    host = (test_host *)user;
    return host->floor;
}

static int test_left(void *user, const cpcwsj89_actor *actor)
{
    test_host *host;
    (void)actor;
    host = (test_host *)user;
    return host->left;
}

static int test_right(void *user, const cpcwsj89_actor *actor)
{
    test_host *host;
    (void)actor;
    host = (test_host *)user;
    return host->right;
}

static int test_hold(void *user, const char *alias)
{
    test_host *host;
    host = (test_host *)user;
    if (strcmp(alias, "walkleft") == 0) return host->hold_left;
    if (strcmp(alias, "walkright") == 0) return host->hold_right;
    return 0;
}

static int test_press(void *user, const char *alias)
{
    test_host *host;
    host = (test_host *)user;
    if (strcmp(alias, "jump") == 0) return host->press_jump;
    return 0;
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
    cpcwsj89_context context;
    cpcwsj89_actor actor;
    test_host host;
    int ok;
    int result;

    ok = 1;
    memset(&host, 0, sizeof(host));
    cpcwsj89_context_defaults(&context);
    cpcwsj89_actor_defaults(&actor);
    context.user = &host;
    context.probe_floor = test_floor;
    context.probe_left_wall = test_left;
    context.probe_right_wall = test_right;
    context.key_hold_alias = test_hold;
    context.key_press_alias = test_press;

    host.left = 1;
    actor.vy = CPCWSJ89_FX_FROM_INT(4);
    result = cpcwsj89_step(&context, &actor);
    ok &= expect_true(result == CPCWSJ89_RESULT_NONE,
                      "touching wall without inward input is not wallslide");

    host.hold_left = 1;
    actor.vy = CPCWSJ89_FX_FROM_INT(4);
    result = cpcwsj89_step(&context, &actor);
    ok &= expect_true((result & CPCWSJ89_RESULT_SLIDING) != 0,
                      "holding toward left wall starts wallslide");
    ok &= expect_true(actor.vy == context.profile.wall_slide_speed,
                      "wallslide clamps falling speed");
    ok &= expect_true(actor.is_wallsliding == 1,
                      "wallslide state is set");

    host.press_jump = 1;
    actor.vy = CPCWSJ89_FX_FROM_INT(4);
    result = cpcwsj89_step(&context, &actor);
    ok &= expect_true((result & CPCWSJ89_RESULT_JUMPED) != 0,
                      "jump while wallsliding performs walljump");
    ok &= expect_true(actor.vx == context.profile.wall_jump_x,
                      "left wall launches actor right");
    ok &= expect_true(actor.vy == context.profile.wall_jump_y,
                      "walljump applies vertical impulse");
    ok &= expect_true(actor.facing == 1,
                      "left-wall jump faces right");
    ok &= expect_true(actor.is_wallsliding == 0,
                      "walljump clears wallslide state");

    host.floor = 1;
    host.press_jump = 0;
    actor.vy = CPCWSJ89_FX_FROM_INT(4);
    result = cpcwsj89_step(&context, &actor);
    ok &= expect_true(result == CPCWSJ89_RESULT_NONE,
                      "floor blocks wallslide");

    if (!ok) return 1;
    printf("CpCwallslideandjump89: PASS\n");
    return 0;
}
