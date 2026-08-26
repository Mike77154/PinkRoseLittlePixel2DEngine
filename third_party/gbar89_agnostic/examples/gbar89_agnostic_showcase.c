/*
    gbar89_agnostic_showcase.c

    Small C89 demo showing backend-agnostic GBAR89 bars:
      horizontal, reverse, vertical, center-out, segmented, overlay, boss layers.
      It records to a command buffer, replays to a software framebuffer, and writes PPM.
*/

#include <stdio.h>
#include "gbar89.h"

#define CANVAS_W 720
#define CANVAS_H 420

static unsigned char g_pixels[CANVAS_H][CANVAS_W][3];

typedef struct DemoCtx {
    int clip_enabled;
    int clip_x;
    int clip_y;
    int clip_w;
    int clip_h;
} DemoCtx;

static unsigned char rr(unsigned long rgba)
{
    return (unsigned char)((rgba >> 24) & 255UL);
}

static unsigned char gg(unsigned long rgba)
{
    return (unsigned char)((rgba >> 16) & 255UL);
}

static unsigned char bb(unsigned long rgba)
{
    return (unsigned char)((rgba >> 8) & 255UL);
}

static void put_px(DemoCtx *ctx, int x, int y, unsigned long rgba)
{
    if (x < 0 || y < 0 || x >= CANVAS_W || y >= CANVAS_H) {
        return;
    }
    if (ctx != 0 && ctx->clip_enabled != 0) {
        if (x < ctx->clip_x || y < ctx->clip_y ||
            x >= ctx->clip_x + ctx->clip_w ||
            y >= ctx->clip_y + ctx->clip_h) {
            return;
        }
    }
    g_pixels[y][x][0] = rr(rgba);
    g_pixels[y][x][1] = gg(rgba);
    g_pixels[y][x][2] = bb(rgba);
}

static void fb_clear(unsigned long rgba)
{
    int x;
    int y;

    for (y = 0; y < CANVAS_H; ++y) {
        for (x = 0; x < CANVAS_W; ++x) {
            g_pixels[y][x][0] = rr(rgba);
            g_pixels[y][x][1] = gg(rgba);
            g_pixels[y][x][2] = bb(rgba);
        }
    }
}

static void sw_rect(void *user, int x, int y, int w, int h,
                    unsigned long rgba)
{
    DemoCtx *ctx;
    int ix;
    int iy;
    int x0;
    int y0;
    int x1;
    int y1;

    ctx = (DemoCtx *)user;
    if (w <= 0 || h <= 0) {
        return;
    }
    x0 = x;
    y0 = y;
    x1 = x + w;
    y1 = y + h;
    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (x1 > CANVAS_W) {
        x1 = CANVAS_W;
    }
    if (y1 > CANVAS_H) {
        y1 = CANVAS_H;
    }
    for (iy = y0; iy < y1; ++iy) {
        for (ix = x0; ix < x1; ++ix) {
            put_px(ctx, ix, iy, rgba);
        }
    }
}

static void sw_line(void *user, int x1, int y1, int x2, int y2,
                    unsigned long rgba)
{
    DemoCtx *ctx;
    int dx;
    int dy;
    int sx;
    int sy;
    int err;
    int e2;
    int done;

    ctx = (DemoCtx *)user;
    dx = x2 >= x1 ? x2 - x1 : x1 - x2;
    dy = y2 >= y1 ? y2 - y1 : y1 - y2;
    sx = x1 < x2 ? 1 : -1;
    sy = y1 < y2 ? 1 : -1;
    err = dx - dy;
    done = 0;
    while (done == 0) {
        put_px(ctx, x1, y1, rgba);
        if (x1 == x2 && y1 == y2) {
            done = 1;
        } else {
            e2 = err * 2;
            if (e2 > -dy) {
                err -= dy;
                x1 += sx;
            }
            if (e2 < dx) {
                err += dx;
                y1 += sy;
            }
        }
    }
}

static void sw_sprite(void *user, int sprite_id,
                      int sx, int sy, int sw, int sh,
                      int dx, int dy, int dw, int dh,
                      unsigned long tint_rgba)
{
    (void)user;
    (void)sprite_id;
    (void)sx;
    (void)sy;
    (void)sw;
    (void)sh;
    (void)dx;
    (void)dy;
    (void)dw;
    (void)dh;
    (void)tint_rgba;
}

static void sw_triangles(void *user,
                         const GBar89_Vertex *vertices,
                         int vertex_count,
                         const int *indices,
                         int index_count,
                         int sprite_id)
{
    (void)user;
    (void)vertices;
    (void)vertex_count;
    (void)indices;
    (void)index_count;
    (void)sprite_id;
}

static void sw_push_clip(void *user, int x, int y, int w, int h)
{
    DemoCtx *ctx;

    ctx = (DemoCtx *)user;
    ctx->clip_enabled = 1;
    ctx->clip_x = x;
    ctx->clip_y = y;
    ctx->clip_w = w;
    ctx->clip_h = h;
}

static void sw_pop_clip(void *user)
{
    DemoCtx *ctx;

    ctx = (DemoCtx *)user;
    ctx->clip_enabled = 0;
}

static int save_ppm(const char *path)
{
    FILE *fp;
    int y;

    fp = fopen(path, "wb");
    if (fp == 0) {
        return 0;
    }
    fprintf(fp, "P6\n%d %d\n255\n", CANVAS_W, CANVAS_H);
    for (y = 0; y < CANVAS_H; ++y) {
        fwrite(g_pixels[y], 1, CANVAS_W * 3, fp);
    }
    fclose(fp);
    return 1;
}

static void draw_grid(GBar89_RenderOps *ops)
{
    int x;
    int y;

    for (x = 40; x < CANVAS_W; x += 40) {
        ops->draw_rect(ops->user, x, 0, 1, CANVAS_H,
                       GBAR89_RGBA(18, 25, 33, 255));
    }
    for (y = 40; y < CANVAS_H; y += 40) {
        ops->draw_rect(ops->user, 0, y, CANVAS_W, 1,
                       GBAR89_RGBA(18, 25, 33, 255));
    }
}

static void emit_showcase(GBar89_RenderOps *ops)
{
    GBar89_Meter m;

    gbar89_preset_health(&m);
    gbar89_set_rect(&m, 60, 50, 430, 28);
    gbar89_set_range(&m, 0, 100);
    gbar89_set_value(&m, 78);
    gbar89_set_visual_value(&m, 78);
    gbar89_set_lag_value(&m, 94);
    gbar89_set_pattern(&m, GBAR89_PATTERN_TICKS, 16, 2);
    gbar89_add_marker(&m, 25);
    gbar89_add_marker(&m, 50);
    gbar89_add_marker(&m, 75);
    gbar89_draw(&m, ops);

    gbar89_preset_health(&m);
    gbar89_set_rect(&m, 60, 98, 430, 28);
    gbar89_set_range(&m, 0, 100);
    gbar89_set_direction(&m, GBAR89_DIR_RIGHT_TO_LEFT);
    gbar89_set_value(&m, 31);
    gbar89_set_visual_value(&m, 31);
    gbar89_set_lag_value(&m, 63);
    gbar89_set_pattern(&m, GBAR89_PATTERN_CROSSHATCH, 12, 1);
    gbar89_draw(&m, ops);

    gbar89_preset_segmented(&m, 12);
    gbar89_set_rect(&m, 60, 146, 430, 32);
    gbar89_set_range(&m, 0, 120);
    gbar89_set_value(&m, 83);
    gbar89_set_visual_value(&m, 83);
    m.flags |= GBAR89_FLAG_AUTO_STATE;
    gbar89_draw(&m, ops);

    gbar89_preset_armor_overlay(&m);
    gbar89_set_rect(&m, 60, 198, 430, 32);
    gbar89_set_range(&m, 0, 100);
    gbar89_set_value(&m, 61);
    gbar89_set_visual_value(&m, 61);
    gbar89_set_lag_value(&m, 76);
    gbar89_set_overlay_range(&m, 0, 100);
    gbar89_set_overlay_value(&m, 38);
    gbar89_set_overlay_visual_value(&m, 38);
    gbar89_set_state(&m, GBAR89_STATE_POISONED);
    m.flags &= ~GBAR89_FLAG_AUTO_STATE;
    gbar89_set_pattern(&m, GBAR89_PATTERN_DOTS, 10, 2);
    gbar89_draw(&m, ops);

    gbar89_preset_boss_layered(&m, 4, 1000);
    gbar89_set_rect(&m, 60, 254, 430, 24);
    gbar89_set_range(&m, 0, 4000);
    gbar89_set_value(&m, 2850);
    gbar89_set_visual_value(&m, 2850);
    gbar89_set_lag_value(&m, 3200);
    gbar89_draw(&m, ops);

    gbar89_preset_progress(&m);
    gbar89_set_rect(&m, 60, 310, 430, 24);
    gbar89_set_range(&m, 0, 1000);
    gbar89_set_value(&m, 440);
    gbar89_set_visual_value(&m, 440);
    gbar89_set_direction(&m, GBAR89_DIR_CENTER_OUT);
    gbar89_draw(&m, ops);

    gbar89_preset_stamina(&m);
    gbar89_set_rect(&m, 550, 50, 36, 286);
    gbar89_set_range(&m, 0, 100);
    gbar89_set_value(&m, 72);
    gbar89_set_visual_value(&m, 72);
    gbar89_set_direction(&m, GBAR89_DIR_BOTTOM_TO_TOP);
    gbar89_set_pattern(&m, GBAR89_PATTERN_HORIZONTAL_STRIPES, 14, 2);
    m.flags |= GBAR89_FLAG_DRAW_PATTERN;
    gbar89_draw(&m, ops);

    gbar89_preset_progress(&m);
    gbar89_set_rect(&m, 610, 50, 36, 286);
    gbar89_set_range(&m, 0, 100);
    gbar89_set_value(&m, 56);
    gbar89_set_visual_value(&m, 56);
    gbar89_set_direction(&m, GBAR89_DIR_TOP_TO_BOTTOM);
    gbar89_draw(&m, ops);
}

int main(void)
{
    DemoCtx ctx;
    GBar89_CommandBuffer cb;
    GBar89_RenderOps record_ops;
    GBar89_RenderOps sw_ops;
    const char *out_path;

    out_path = "preview/gbar89_agnostic_showcase.ppm";
    ctx.clip_enabled = 0;
    ctx.clip_x = 0;
    ctx.clip_y = 0;
    ctx.clip_w = CANVAS_W;
    ctx.clip_h = CANVAS_H;

    fb_clear(GBAR89_RGBA(9, 12, 17, 255));

    sw_ops.user = &ctx;
    sw_ops.draw_rect = sw_rect;
    sw_ops.draw_line = sw_line;
    sw_ops.draw_sprite = sw_sprite;
    sw_ops.draw_triangles = sw_triangles;
    sw_ops.push_clip = sw_push_clip;
    sw_ops.pop_clip = sw_pop_clip;
    sw_ops.draw_text = 0;
    sw_ops.measure_text = 0;

    draw_grid(&sw_ops);

    gbar89_command_buffer_init(&cb);
    record_ops = gbar89_command_buffer_make_ops(&cb);
    emit_showcase(&record_ops);
    gbar89_command_buffer_replay(&cb, &sw_ops);

    if (!save_ppm(out_path)) {
        fprintf(stderr, "could not write %s\n", out_path);
        return 1;
    }

    printf("wrote %s\n", out_path);
    printf("commands=%d vertices=%d indices=%d overflow=%d\n",
           cb.command_count, cb.vertex_count, cb.index_count,
           gbar89_command_buffer_overflowed(&cb));
    return gbar89_command_buffer_overflowed(&cb) ? 2 : 0;
}
