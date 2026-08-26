#include "../src/anim2d_fixed.h"
#include <stdio.h>

#define TEST_W 4
#define TEST_H 4

static anim2d_u32 pixels_a[TEST_W * TEST_H];
static anim2d_u32 pixels_b[TEST_W * TEST_H];
static anim2d_u32 pixels_c[TEST_W * TEST_H];

static int g_failed = 0;

static void test_expect_int(const char *label, int got, int expected)
{
    if (got != expected) {
        printf("FAIL: %s (got %d expected %d)\n", label, got, expected);
        g_failed = 1;
    }
}

static void test_player_loop(void)
{
    anim2d_surface_t s0;
    anim2d_surface_t s1;
    anim2d_surface_t s2;
    const anim2d_surface_t *surfaces[3];
    anim2d_frame_t frames[3];
    anim2d_keyframe_t keys[3];
    anim2d_clip_t clip;
    anim2d_player_t player;
    anim2d_u16 durations[3];

    anim2d_surface_init(&s0, TEST_W, TEST_H, TEST_W, pixels_a);
    anim2d_surface_init(&s1, TEST_W, TEST_H, TEST_W, pixels_b);
    anim2d_surface_init(&s2, TEST_W, TEST_H, TEST_W, pixels_c);

    surfaces[0] = &s0;
    surfaces[1] = &s1;
    surfaces[2] = &s2;

    durations[0] = 2;
    durations[1] = 3;
    durations[2] = 1;

    anim2d_build_frames_from_surfaces((const anim2d_surface_t *const *)surfaces, 3, 0, 0, frames, 3);
    anim2d_build_clip_variable(frames, durations, 0, 3, keys, 3, &clip, ANIM2D_CLIP_LOOP);
    anim2d_player_init(&player, &clip);

    test_expect_int("loop start", player.key_index, 0);
    anim2d_player_update(&player, 1);
    test_expect_int("loop t1", player.key_index, 0);
    anim2d_player_update(&player, 1);
    test_expect_int("loop t2", player.key_index, 1);
    anim2d_player_update(&player, 2);
    test_expect_int("loop t4", player.key_index, 1);
    anim2d_player_update(&player, 1);
    test_expect_int("loop t5", player.key_index, 2);
    anim2d_player_update(&player, 1);
    test_expect_int("loop t6", player.key_index, 0);
}

static void test_pingpong(void)
{
    anim2d_surface_t s0;
    anim2d_surface_t s1;
    anim2d_surface_t s2;
    const anim2d_surface_t *surfaces[3];
    anim2d_frame_t frames[3];
    anim2d_keyframe_t keys[3];
    anim2d_clip_t clip;
    anim2d_player_t player;

    anim2d_surface_init(&s0, TEST_W, TEST_H, TEST_W, pixels_a);
    anim2d_surface_init(&s1, TEST_W, TEST_H, TEST_W, pixels_b);
    anim2d_surface_init(&s2, TEST_W, TEST_H, TEST_W, pixels_c);

    surfaces[0] = &s0;
    surfaces[1] = &s1;
    surfaces[2] = &s2;

    anim2d_build_frames_from_surfaces((const anim2d_surface_t *const *)surfaces, 3, 0, 0, frames, 3);
    anim2d_build_clip_constant(frames, 3, 1, keys, 3, &clip, ANIM2D_CLIP_PINGPONG);
    anim2d_player_init(&player, &clip);

    test_expect_int("pingpong start", player.key_index, 0);
    anim2d_player_update(&player, 1);
    test_expect_int("pingpong 1", player.key_index, 1);
    anim2d_player_update(&player, 1);
    test_expect_int("pingpong 2", player.key_index, 2);
    anim2d_player_update(&player, 1);
    test_expect_int("pingpong 3", player.key_index, 1);
    anim2d_player_update(&player, 1);
    test_expect_int("pingpong 4", player.key_index, 0);
    anim2d_player_update(&player, 1);
    test_expect_int("pingpong 5", player.key_index, 1);
}

static void test_scene_order(void)
{
    anim2d_instance_t a;
    anim2d_instance_t b;
    anim2d_instance_t c;
    anim2d_scene_t scene;

    anim2d_instance_init(&a, 0);
    anim2d_instance_init(&b, 0);
    anim2d_instance_init(&c, 0);

    a.sort_key = 10;
    b.sort_key = -3;
    c.sort_key = 5;

    anim2d_scene_reset(&scene);
    anim2d_scene_push(&scene, &a);
    anim2d_scene_push(&scene, &b);
    anim2d_scene_push(&scene, &c);

    test_expect_int("scene count", scene.count, 3);
    test_expect_int("scene first", scene.items[0]->sort_key, -3);
    test_expect_int("scene second", scene.items[1]->sort_key, 5);
    test_expect_int("scene third", scene.items[2]->sort_key, 10);
}

int main(void)
{
    test_player_loop();
    test_pingpong();
    test_scene_order();

    if (g_failed) {
        return 1;
    }

    printf("All tests passed.\n");
    return 0;
}
