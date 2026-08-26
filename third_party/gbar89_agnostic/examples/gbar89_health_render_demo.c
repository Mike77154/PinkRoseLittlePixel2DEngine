/*
    gbar89_health_render_demo.c

    Tiny C89 software-render test for GBAR89.

    Build from the extracted gbar89 folder:
      cc -std=c89 -Wall -Wextra -Werror -pedantic \
         -Igbar89/include gbar89/src/gbar89.c gbar89_health_render_demo.c \
         -o gbar89_health_render_demo

    Run:
      ./gbar89_health_render_demo

    Output:
      gbar89_health_render.ppm

    The image is rendered by GBAR89 through its callback API:
      game values -> GBAR89 command buffer -> software framebuffer -> PPM file
*/

#include <stdio.h>
#include <string.h>
#include "gbar89.h"

#define CANVAS_W 640
#define CANVAS_H 360

static unsigned char g_fb[CANVAS_H][CANVAS_W][3];

typedef struct DemoContext {
    int clip_enabled;
    int clip_x;
    int clip_y;
    int clip_w;
    int clip_h;
} DemoContext;

static unsigned char rgba_r(unsigned long rgba)
{
    return (unsigned char)((rgba >> 24) & 255UL);
}

static unsigned char rgba_g(unsigned long rgba)
{
    return (unsigned char)((rgba >> 16) & 255UL);
}

static unsigned char rgba_b(unsigned long rgba)
{
    return (unsigned char)((rgba >> 8) & 255UL);
}

static void put_px(DemoContext *ctx, int x, int y, unsigned long rgba)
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
    g_fb[y][x][0] = rgba_r(rgba);
    g_fb[y][x][1] = rgba_g(rgba);
    g_fb[y][x][2] = rgba_b(rgba);
}

static void clear_fb(unsigned long rgba)
{
    int y;
    int x;

    for (y = 0; y < CANVAS_H; ++y) {
        for (x = 0; x < CANVAS_W; ++x) {
            g_fb[y][x][0] = rgba_r(rgba);
            g_fb[y][x][1] = rgba_g(rgba);
            g_fb[y][x][2] = rgba_b(rgba);
        }
    }
}

static void sw_draw_rect(void *user, int x, int y, int w, int h,
                         unsigned long rgba)
{
    DemoContext *ctx;
    int ix;
    int iy;
    int x0;
    int y0;
    int x1;
    int y1;

    ctx = (DemoContext *)user;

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

static void sw_draw_line(void *user, int x1, int y1, int x2, int y2,
                         unsigned long rgba)
{
    DemoContext *ctx;
    int dx;
    int dy;
    int sx;
    int sy;
    int err;
    int e2;
    int done;

    ctx = (DemoContext *)user;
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

static void sw_draw_sprite(void *user, int sprite_id,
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

static void sw_draw_triangles(void *user,
                              const GBar89_Vertex *vertices,
                              int vertex_count,
                              const int *indices,
                              int index_count,
                              int sprite_id)
{
    DemoContext *ctx;
    int i;

    (void)indices;
    (void)index_count;
    (void)sprite_id;

    ctx = (DemoContext *)user;

    /* This demo uses linear HP bars, so triangles are not needed.
       Plotting the submitted vertices still makes radial/mask calls visible. */
    for (i = 0; i < vertex_count; ++i) {
        sw_draw_rect(ctx, vertices[i].x - 1, vertices[i].y - 1, 3, 3,
                     vertices[i].color);
    }
}

static void sw_push_clip(void *user, int x, int y, int w, int h)
{
    DemoContext *ctx;

    ctx = (DemoContext *)user;
    ctx->clip_enabled = 1;
    ctx->clip_x = x;
    ctx->clip_y = y;
    ctx->clip_w = w;
    ctx->clip_h = h;
}

static void sw_pop_clip(void *user)
{
    DemoContext *ctx;

    ctx = (DemoContext *)user;
    ctx->clip_enabled = 0;
}

static const char (*font_get(char c))[6]
{
    static const char blank[7][6] = {
        ".....", ".....", ".....", ".....", ".....", ".....", "....."
    };
    static const char a[7][6] = {
        ".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"
    };
    static const char b[7][6] = {
        "####.", "#...#", "#...#", "####.", "#...#", "#...#", "####."
    };
    static const char c_[7][6] = {
        ".####", "#....", "#....", "#....", "#....", "#....", ".####"
    };
    static const char d[7][6] = {
        "####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####."
    };
    static const char e[7][6] = {
        "#####", "#....", "#....", "####.", "#....", "#....", "#####"
    };
    static const char f[7][6] = {
        "#####", "#....", "#....", "####.", "#....", "#....", "#...."
    };
    static const char g[7][6] = {
        ".####", "#....", "#....", "#.###", "#...#", "#...#", ".###."
    };
    static const char h[7][6] = {
        "#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"
    };
    static const char i_[7][6] = {
        "#####", "..#..", "..#..", "..#..", "..#..", "..#..", "#####"
    };
    static const char k[7][6] = {
        "#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#"
    };
    static const char l[7][6] = {
        "#....", "#....", "#....", "#....", "#....", "#....", "#####"
    };
    static const char m[7][6] = {
        "#...#", "##.##", "#.#.#", "#...#", "#...#", "#...#", "#...#"
    };
    static const char n[7][6] = {
        "#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#", "#...#"
    };
    static const char o[7][6] = {
        ".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."
    };
    static const char p[7][6] = {
        "####.", "#...#", "#...#", "####.", "#....", "#....", "#...."
    };
    static const char r[7][6] = {
        "####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"
    };
    static const char s[7][6] = {
        ".####", "#....", "#....", ".###.", "....#", "....#", "####."
    };
    static const char t[7][6] = {
        "#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."
    };
    static const char u[7][6] = {
        "#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."
    };
    static const char v[7][6] = {
        "#...#", "#...#", "#...#", "#...#", ".#.#.", ".#.#.", "..#.."
    };
    static const char w[7][6] = {
        "#...#", "#...#", "#...#", "#.#.#", "#.#.#", "##.##", "#...#"
    };
    static const char y_[7][6] = {
        "#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.."
    };
    static const char zero[7][6] = {
        ".###.", "#...#", "#..##", "#.#.#", "##..#", "#...#", ".###."
    };
    static const char one[7][6] = {
        "..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."
    };
    static const char two[7][6] = {
        ".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####"
    };
    static const char three[7][6] = {
        "####.", "....#", "....#", ".###.", "....#", "....#", "####."
    };
    static const char four[7][6] = {
        "#...#", "#...#", "#...#", "#####", "....#", "....#", "....#"
    };
    static const char five[7][6] = {
        "#####", "#....", "#....", "####.", "....#", "#...#", ".###."
    };
    static const char six[7][6] = {
        ".###.", "#....", "#....", "####.", "#...#", "#...#", ".###."
    };
    static const char seven[7][6] = {
        "#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..."
    };
    static const char eight[7][6] = {
        ".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###."
    };
    static const char nine[7][6] = {
        ".###.", "#...#", "#...#", ".####", "....#", "....#", ".###."
    };
    static const char slash[7][6] = {
        "....#", "...#.", "...#.", "..#..", ".#...", ".#...", "#...."
    };
    static const char colon[7][6] = {
        ".....", "..#..", "..#..", ".....", "..#..", "..#..", "....."
    };
    static const char percent[7][6] = {
        "##..#", "##.#.", "...#.", "..#..", ".#...", ".#.##", "#..##"
    };
    static const char dash[7][6] = {
        ".....", ".....", ".....", ".###.", ".....", ".....", "....."
    };

    switch (c) {
    case 'A': return a;
    case 'B': return b;
    case 'C': return c_;
    case 'D': return d;
    case 'E': return e;
    case 'F': return f;
    case 'G': return g;
    case 'H': return h;
    case 'I': return i_;
    case 'K': return k;
    case 'L': return l;
    case 'M': return m;
    case 'N': return n;
    case 'O': return o;
    case 'P': return p;
    case 'R': return r;
    case 'S': return s;
    case 'T': return t;
    case 'U': return u;
    case 'V': return v;
    case 'W': return w;
    case 'Y': return y_;
    case '0': return zero;
    case '1': return one;
    case '2': return two;
    case '3': return three;
    case '4': return four;
    case '5': return five;
    case '6': return six;
    case '7': return seven;
    case '8': return eight;
    case '9': return nine;
    case '/': return slash;
    case ':': return colon;
    case '%': return percent;
    case '-': return dash;
    default: return blank;
    }
}

static void draw_char(DemoContext *ctx, int x, int y, char c,
                      unsigned long rgba, int scale)
{
    const char (*glyph)[6];
    int gy;
    int gx;

    glyph = font_get(c);
    for (gy = 0; gy < 7; ++gy) {
        for (gx = 0; gx < 5; ++gx) {
            if (glyph[gy][gx] == '#') {
                sw_draw_rect(ctx, x + gx * scale, y + gy * scale,
                             scale, scale, rgba);
            }
        }
    }
}

static void draw_text(DemoContext *ctx, int x, int y, const char *text,
                      unsigned long rgba, int scale)
{
    int i;
    int advance;

    advance = 6 * scale;
    i = 0;
    while (text[i] != '\0') {
        if (text[i] != ' ') {
            draw_char(ctx, x + i * advance, y, text[i], rgba, scale);
        }
        ++i;
    }
}

static void decorate_panel(DemoContext *ctx)
{
    sw_draw_rect(ctx, 0, 0, CANVAS_W, CANVAS_H, 0x0B0F14FFUL);
    sw_draw_rect(ctx, 20, 20, CANVAS_W - 40, CANVAS_H - 40, 0x111923FFUL);
    sw_draw_rect(ctx, 20, 20, CANVAS_W - 40, 2, 0x2C3E50FFUL);
    sw_draw_rect(ctx, 20, CANVAS_H - 22, CANVAS_W - 40, 2, 0x2C3E50FFUL);
    sw_draw_rect(ctx, 20, 20, 2, CANVAS_H - 40, 0x2C3E50FFUL);
    sw_draw_rect(ctx, CANVAS_W - 22, 20, 2, CANVAS_H - 40, 0x2C3E50FFUL);

    draw_text(ctx, 36, 36, "GBAR89 HP CALLBACK RENDER TEST", 0xE6EDF3FFUL, 2);
    draw_text(ctx, 36, 70, "COMMAND BUFFER - SOFTWARE BACKEND - C89", 0x8FA7BCFFUL, 1);
}

static void configure_common_hp(GBar89_Meter *m, int x, int y,
                                int w, int h, long hp)
{
    gbar89_init(m);
    gbar89_set_rect(m, x, y, w, h);
    gbar89_set_range(m, 0, 100);
    gbar89_set_value(m, hp);
    m->visual_value = hp;
    m->flags |= GBAR89_FLAG_DRAW_MARKERS |
                GBAR89_FLAG_DRAW_PATTERN |
                GBAR89_FLAG_DAMAGE_LAG |
                GBAR89_FLAG_AUTO_STATE;
    m->style.border_size = 2;
    m->style.marker_size = 2;
    m->style.padding_left = 3;
    m->style.padding_top = 3;
    m->style.padding_right = 3;
    m->style.padding_bottom = 3;
    gbar89_add_marker(m, 25);
    gbar89_add_marker(m, 50);
    gbar89_add_marker(m, 75);
}

static void emit_bars(GBar89_RenderOps *ops)
{
    GBar89_Meter fine;
    GBar89_Meter caution;
    GBar89_Meter danger;
    GBar89_Meter poison;
    GBar89_Meter boss;

    configure_common_hp(&fine, 190, 106, 360, 28, 72);
    fine.lag_value = 92;
    gbar89_set_pattern(&fine, GBAR89_PATTERN_TICKS, 16, 2);
    gbar89_tick(&fine, 0);
    gbar89_draw(&fine, ops);

    configure_common_hp(&caution, 190, 158, 360, 28, 28);
    caution.lag_value = 55;
    gbar89_set_pattern(&caution, GBAR89_PATTERN_CROSSHATCH, 12, 1);
    gbar89_tick(&caution, 0);
    gbar89_draw(&caution, ops);

    configure_common_hp(&danger, 190, 210, 360, 28, 12);
    danger.lag_value = 40;
    gbar89_set_pattern(&danger, GBAR89_PATTERN_VERTICAL_STRIPES, 10, 2);
    gbar89_tick(&danger, 0);
    gbar89_draw(&danger, ops);

    configure_common_hp(&poison, 190, 262, 360, 28, 61);
    poison.lag_value = 78;
    poison.flags &= ~GBAR89_FLAG_AUTO_STATE;
    poison.flags |= GBAR89_FLAG_DRAW_VALUE_OVERLAY;
    gbar89_set_state(&poison, GBAR89_STATE_POISONED);
    gbar89_set_overlay_range(&poison, 0, 100);
    gbar89_set_overlay_value(&poison, 35);
    poison.overlay_visual_value = 35;
    gbar89_set_overlay_direction(&poison, GBAR89_DIR_RIGHT_TO_LEFT);
    gbar89_set_pattern(&poison, GBAR89_PATTERN_DOTS, 9, 2);
    gbar89_tick(&poison, 0);
    gbar89_draw(&poison, ops);

    gbar89_init(&boss);
    gbar89_set_rect(&boss, 190, 314, 280, 20);
    gbar89_set_range(&boss, 0, 3000);
    gbar89_set_layers(&boss, 3, 1000);
    boss.flags |= GBAR89_FLAG_LAYERED |
                  GBAR89_FLAG_DRAW_LAYER_PIPS |
                  GBAR89_FLAG_DRAW_PATTERN |
                  GBAR89_FLAG_DAMAGE_LAG;
    boss.style.border_size = 2;
    boss.style.padding_left = 2;
    boss.style.padding_top = 2;
    boss.style.padding_right = 2;
    boss.style.padding_bottom = 2;
    gbar89_set_value(&boss, 2450);
    boss.visual_value = 2450;
    boss.lag_value = 2700;
    gbar89_set_pattern(&boss, GBAR89_PATTERN_TICKS, 14, 2);
    gbar89_tick(&boss, 0);
    gbar89_draw(&boss, ops);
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
        fwrite(g_fb[y], 1, CANVAS_W * 3, fp);
    }

    fclose(fp);
    return 1;
}

int main(void)
{
    DemoContext ctx;
    GBar89_CommandBuffer command_buffer;
    GBar89_RenderOps command_ops;
    GBar89_RenderOps software_ops;
    const char *out_path;

    ctx.clip_enabled = 0;
    ctx.clip_x = 0;
    ctx.clip_y = 0;
    ctx.clip_w = CANVAS_W;
    ctx.clip_h = CANVAS_H;
    out_path = "gbar89_health_render.ppm";

    clear_fb(0x0B0F14FFUL);
    decorate_panel(&ctx);

    gbar89_command_buffer_init(&command_buffer);
    command_ops = gbar89_command_buffer_make_ops(&command_buffer);
    emit_bars(&command_ops);

    software_ops.user = &ctx;
    software_ops.draw_rect = sw_draw_rect;
    software_ops.draw_line = sw_draw_line;
    software_ops.draw_sprite = sw_draw_sprite;
    software_ops.draw_triangles = sw_draw_triangles;
    software_ops.push_clip = sw_push_clip;
    software_ops.pop_clip = sw_pop_clip;
    software_ops.draw_text = 0;
    software_ops.measure_text = 0;

    gbar89_command_buffer_replay(&command_buffer, &software_ops);

    draw_text(&ctx, 48, 108, "FINE", 0xE6EDF3FFUL, 2);
    draw_text(&ctx, 48, 126, "72/100", 0x8FA7BCFFUL, 1);
    draw_text(&ctx, 48, 160, "CAUTION", 0xE6EDF3FFUL, 2);
    draw_text(&ctx, 48, 178, "28/100", 0x8FA7BCFFUL, 1);
    draw_text(&ctx, 48, 212, "DANGER", 0xE6EDF3FFUL, 2);
    draw_text(&ctx, 48, 230, "12/100", 0x8FA7BCFFUL, 1);
    draw_text(&ctx, 48, 264, "POISON", 0xE6EDF3FFUL, 2);
    draw_text(&ctx, 48, 282, "61/100 ARMOR 35%", 0x8FA7BCFFUL, 1);
    draw_text(&ctx, 48, 314, "BOSS", 0xE6EDF3FFUL, 2);
    draw_text(&ctx, 48, 332, "2450/3000", 0x8FA7BCFFUL, 1);

    if (!save_ppm(out_path)) {
        fprintf(stderr, "could not write %s\n", out_path);
        return 1;
    }

    printf("wrote %s\n", out_path);
    printf("gbar commands=%d vertices=%d indices=%d overflow=%d\n",
           command_buffer.command_count,
           command_buffer.vertex_count,
           command_buffer.index_count,
           gbar89_command_buffer_overflowed(&command_buffer));

    return gbar89_command_buffer_overflowed(&command_buffer) ? 2 : 0;
}
