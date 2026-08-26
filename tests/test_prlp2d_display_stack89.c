#include <stdio.h>
#include <string.h>
#include "prlp2d_display_stack89.h"

static int fake_window_create(void *u, const gwc89_config *c) { (void)u; return c != 0; }
static int fake_window_apply(void *u, const gwc89_config *c) { (void)u; return c != 0; }
static int fake_window_destroy(void *u) { (void)u; return 1; }
static int fake_window_query(void *u, int *w, int *h) { (void)u; *w = 1280; *h = 720; return 1; }
static int fake_video_apply(void *u, const gvc89_config *c, const gvc89_rect *r, int ow, int oh)
{ (void)u; return c != 0 && r != 0 && ow > 0 && oh > 0; }
static int fake_gameplay_apply(void *u, const gpss89_config *c) { (void)u; return c != 0; }

int main(void)
{
    PRLP2DDisplayStack89 d;
    gwc89_provider wp;
    gvc89_provider vp;
    gpss89_provider gp;
    const char *a[2];
    int truth;
    prlp2d_display89_init(&d);
    memset(&wp, 0, sizeof(wp));
    wp.create_window = fake_window_create;
    wp.apply_window = fake_window_apply;
    wp.destroy_window = fake_window_destroy;
    wp.query_client_size = fake_window_query;
    prlp2d_display89_set_window_provider(&d, &wp);
    memset(&vp, 0, sizeof(vp)); vp.apply_video = fake_video_apply;
    prlp2d_display89_set_video_provider(&d, &vp);
    memset(&gp, 0, sizeof(gp)); gp.apply_gameplay_screen = fake_gameplay_apply;
    prlp2d_display89_set_gameplay_provider(&d, &gp);

    if (d.window.config.client_width != 960 || d.window.config.client_height != 540) return 10;
    if (d.video.config.resolution_width != 640 || d.video.config.resolution_height != 360) return 11;
    if (d.gameplay.config.camera_draw_width != 640 || d.gameplay.config.camera_draw_height != 360) return 12;

    a[0] = "1280"; a[1] = "720";
    if (prlp2d_display89_action(&d, "video_output_size", a, 2) <= 0) return 20;
    a[0] = "integer";
    if (prlp2d_display89_action(&d, "screen_scale", a, 1) <= 0) return 21;
    if (d.video.presentation.width != 1280 || d.video.presentation.height != 720) return 22;

    a[0] = "320"; a[1] = "180";
    if (prlp2d_display89_action(&d, "video_resolution", a, 2) <= 0) return 30;
    if (d.window.config.client_width != 960 || d.gameplay.config.camera_draw_width != 640) return 31;

    a[0] = "320"; a[1] = "180";
    if (prlp2d_display89_action(&d, "camera_size_draw", a, 2) <= 0) return 40;
    a[0] = "1000"; a[1] = "800";
    if (prlp2d_display89_action(&d, "scene_screen_size", a, 2) <= 0) return 41;
    a[0] = "999"; a[1] = "999";
    if (prlp2d_display89_action(&d, "camera_screen_pos", a, 2) <= 0) return 42;
    if (d.gameplay.config.camera_x != 680 || d.gameplay.config.camera_y != 620) return 43;

    truth = 0;
    if (prlp2d_display89_condition(&d, "video_integer_scale", &truth) <= 0 || !truth) return 50;
    if (prlp2d_display89_condition(&d, "camera_clamped", &truth) <= 0 || !truth) return 51;

    if (!gwc89_create(&d.window)) return 60;
    if (!gwc89_refresh(&d.window)) return 61;
    if (d.window.observed_client_width != 1280 || d.window.observed_client_height != 720) return 62;
    if (d.video.config.resolution_width != 320 || d.gameplay.config.scene_screen_width != 1000) return 63;

    printf("G2 Display Sextet89: PASS window=%dx%d video=%dx%d camera=%dx%d scene=%dx%d pos=%d,%d\n",
           d.window.observed_client_width, d.window.observed_client_height,
           d.video.config.resolution_width, d.video.config.resolution_height,
           d.gameplay.config.camera_draw_width, d.gameplay.config.camera_draw_height,
           d.gameplay.config.scene_screen_width, d.gameplay.config.scene_screen_height,
           d.gameplay.config.camera_x, d.gameplay.config.camera_y);
    return 0;
}
