#include "../src/anim2d_fixed.h"
#include <stdio.h>
#include <string.h>

#define DEMO_W 160
#define DEMO_H 120
#define SPRITE_W 32
#define SPRITE_H 32
#define DEMO_FRAMES 24

static anim2d_u32 canvas_pixels[DEMO_W * DEMO_H];
static anim2d_u32 atlas_pixels[SPRITE_W * 3 * SPRITE_H];
static anim2d_u32 blink0_pixels[SPRITE_W * SPRITE_H];
static anim2d_u32 blink1_pixels[SPRITE_W * SPRITE_H];
static anim2d_u32 blink2_pixels[SPRITE_W * SPRITE_H];

static anim2d_surface_t canvas;
static anim2d_surface_t atlas;
static anim2d_surface_t blink0;
static anim2d_surface_t blink1;
static anim2d_surface_t blink2;

static void demo_put(anim2d_surface_t *surface, int x, int y, anim2d_u32 color)
{
    if (surface == 0 || surface->pixels == 0) {
        return;
    }
    if (x < 0 || y < 0 || x >= surface->width || y >= surface->height) {
        return;
    }
    surface->pixels[y * surface->stride_pixels + x] = color;
}

static void demo_disc(anim2d_surface_t *surface, int cx, int cy, int radius, anim2d_u32 color)
{
    int x;
    int y;
    int dx;
    int dy;

    for (y = cy - radius; y <= cy + radius; ++y) {
        for (x = cx - radius; x <= cx + radius; ++x) {
            dx = x - cx;
            dy = y - cy;
            if (dx * dx + dy * dy <= radius * radius) {
                demo_put(surface, x, y, color);
            }
        }
    }
}

static void demo_eye(anim2d_surface_t *surface, int x, int y, int blink)
{
    if (blink != 0) {
        anim2d_surface_fill_rect(surface, x - 2, y, 5, 1, ANIM2D_RGBA(25, 25, 25, 255));
    } else {
        demo_disc(surface, x, y, 2, ANIM2D_RGBA(20, 20, 20, 255));
        demo_disc(surface, x, y, 1, ANIM2D_RGBA(250, 250, 250, 255));
    }
}

static void demo_make_orb(anim2d_surface_t *surface, anim2d_u32 body_color, int offset_x, int blink)
{
    anim2d_surface_clear(surface, ANIM2D_RGBA(0, 0, 0, 0));
    demo_disc(surface, 16 + offset_x, 17, 10, ANIM2D_RGBA(0, 0, 0, 96));
    demo_disc(surface, 16 + offset_x, 14, 10, body_color);
    demo_disc(surface, 12 + offset_x, 10, 3, ANIM2D_RGBA(255, 255, 255, 180));
    demo_eye(surface, 13 + offset_x, 14, blink);
    demo_eye(surface, 19 + offset_x, 14, blink);
    anim2d_surface_fill_rect(surface, 10 + offset_x, 20, 12, 3, ANIM2D_RGBA(40, 0, 70, 220));
}

static int demo_write_ppm(const char *path, const anim2d_surface_t *surface)
{
    FILE *fp;
    int x;
    int y;
    anim2d_u32 px;

    fp = fopen(path, "wb");
    if (fp == 0) {
        return 0;
    }

    fprintf(fp, "P6\n%d %d\n255\n", surface->width, surface->height);
    for (y = 0; y < surface->height; ++y) {
        for (x = 0; x < surface->width; ++x) {
            px = surface->pixels[y * surface->stride_pixels + x];
            fputc((int)ANIM2D_GET_R(px), fp);
            fputc((int)ANIM2D_GET_G(px), fp);
            fputc((int)ANIM2D_GET_B(px), fp);
        }
    }

    fclose(fp);
    return 1;
}

int main(void)
{
    anim2d_surface_t *blink_surfaces[3];
    anim2d_frame_t walk_frames[3];
    anim2d_frame_t blink_frames[3];
    anim2d_keyframe_t walk_keys[6];
    anim2d_keyframe_t blink_keys[6];
    anim2d_u16 blink_durations[3];
    anim2d_clip_t walk_clip;
    anim2d_clip_t blink_clip;
    anim2d_instance_t walker;
    anim2d_instance_t blinker;
    anim2d_instance_t mirror;
    anim2d_scene_t scene;
    char path[64];
    int i;

    anim2d_surface_init(&canvas, DEMO_W, DEMO_H, DEMO_W, canvas_pixels);
    anim2d_surface_init(&atlas, SPRITE_W * 3, SPRITE_H, SPRITE_W * 3, atlas_pixels);
    anim2d_surface_init(&blink0, SPRITE_W, SPRITE_H, SPRITE_W, blink0_pixels);
    anim2d_surface_init(&blink1, SPRITE_W, SPRITE_H, SPRITE_W, blink1_pixels);
    anim2d_surface_init(&blink2, SPRITE_W, SPRITE_H, SPRITE_W, blink2_pixels);

    anim2d_surface_clear(&atlas, ANIM2D_RGBA(0, 0, 0, 0));

    {
        anim2d_surface_t frame_view;
        anim2d_u32 *base_pixels;
        int frame_index;

        for (frame_index = 0; frame_index < 3; ++frame_index) {
            base_pixels = atlas_pixels + frame_index * SPRITE_W;
            anim2d_surface_init(&frame_view, SPRITE_W, SPRITE_H, atlas.stride_pixels, base_pixels);
            demo_make_orb(&frame_view,
                          ANIM2D_RGBA(195, 95 + frame_index * 25, 255, 255),
                          frame_index - 1,
                          0);
        }
    }

    demo_make_orb(&blink0, ANIM2D_RGBA(255, 160, 80, 255), 0, 0);
    demo_make_orb(&blink1, ANIM2D_RGBA(255, 160, 80, 255), 0, 1);
    demo_make_orb(&blink2, ANIM2D_RGBA(255, 160, 80, 255), 0, 0);

    anim2d_build_frames_from_grid(&atlas, 0, 0, SPRITE_W, SPRITE_H, 3, 1, 0, 0, 16, 16, walk_frames, 3);

    blink_surfaces[0] = &blink0;
    blink_surfaces[1] = &blink1;
    blink_surfaces[2] = &blink2;
    anim2d_build_frames_from_surfaces((const anim2d_surface_t *const *)blink_surfaces, 3, 16, 16, blink_frames, 3);

    anim2d_build_clip_constant(walk_frames, 3, 5, walk_keys, 6, &walk_clip, ANIM2D_CLIP_LOOP);

    blink_durations[0] = 18;
    blink_durations[1] = 3;
    blink_durations[2] = 18;
    anim2d_build_clip_variable(blink_frames, blink_durations, 0, 3, blink_keys, 6, &blink_clip, ANIM2D_CLIP_LOOP);

    anim2d_instance_init(&walker, &walk_clip);
    walker.sort_key = 1;
    walker.modulate = anim2d_color_make(255, 255, 255, 255);

    anim2d_instance_init(&mirror, &walk_clip);
    mirror.sort_key = 2;
    mirror.flags = ANIM2D_DRAW_FLIP_X;
    mirror.modulate = anim2d_color_make(160, 255, 220, 220);

    anim2d_instance_init(&blinker, &blink_clip);
    blinker.sort_key = 3;
    blinker.modulate = anim2d_color_make(255, 255, 255, 255);
    anim2d_instance_set_scale(&blinker, ANIM2D_FP_FROM_INT(2), ANIM2D_FP_FROM_INT(2));

    for (i = 0; i < DEMO_FRAMES; ++i) {
        anim2d_surface_draw_checker(&canvas, 12,
                                    ANIM2D_RGBA(38, 32, 54, 255),
                                    ANIM2D_RGBA(28, 24, 42, 255));
        anim2d_surface_fill_rect(&canvas, 0, 90, DEMO_W, 30, ANIM2D_RGBA(44, 68, 88, 255));

        anim2d_instance_set_position(&walker, ANIM2D_FP_FROM_INT(18 + i * 3), ANIM2D_FP_FROM_INT(88));
        anim2d_instance_set_position(&mirror, ANIM2D_FP_FROM_INT(120 - i * 2), ANIM2D_FP_FROM_INT(92));
        anim2d_instance_set_position(&blinker, ANIM2D_FP_FROM_INT(80), ANIM2D_FP_FROM_INT(46));

        anim2d_scene_reset(&scene);
        anim2d_scene_push(&scene, &walker);
        anim2d_scene_push(&scene, &mirror);
        anim2d_scene_push(&scene, &blinker);
        anim2d_scene_draw(&canvas, &scene);

        sprintf(path, "demo_%03d.ppm", i);
        if (!demo_write_ppm(path, &canvas)) {
            fprintf(stderr, "Could not write %s\n", path);
            return 1;
        }

        anim2d_scene_update(&scene, 1);
    }

    return 0;
}
