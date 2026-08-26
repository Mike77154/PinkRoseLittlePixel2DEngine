#include <stdio.h>

#include "vs2d_visual_stack.h"

#define DEMO_W 320
#define DEMO_H 180
#define DEMO_TEX_W 32
#define DEMO_TEX_H 32

static unsigned char g_gr_mem[96UL * 1024UL];
static unsigned char g_ren_mem[320UL * 240UL * 4UL + 16UL * 1024UL];
static unsigned char g_tex_mem[128UL * 1024UL];
static unsigned char g_checker_rgba[DEMO_TEX_W * DEMO_TEX_H * 4];

static void demo_make_checker(void)
{
    int y;
    int x;

    for (y = 0; y < DEMO_TEX_H; ++y) {
        for (x = 0; x < DEMO_TEX_W; ++x) {
            int idx;
            unsigned char c0;
            unsigned char c1;

            idx = (y * DEMO_TEX_W + x) * 4;
            c0 = (((x >> 3) ^ (y >> 3)) & 1) ? 235 : 35;
            c1 = (((x >> 2) + (y >> 2)) & 1) ? 255 : 120;

            g_checker_rgba[idx + 0] = c0;
            g_checker_rgba[idx + 1] = c1;
            g_checker_rgba[idx + 2] = 255;
            g_checker_rgba[idx + 3] = 255;
        }
    }
}

static void demo_frame(VS2D_Stack *stack, void *user_data)
{
    GR_Context *gr;
    GR_TexId *tex_id;
    GR_Color c_bg;
    GR_Color c_panel;
    GR_Color c_white;
    GR_Color c_diag;
    GR_Color c_circle;
    GR_Color c_scissor;
    GR_Color c_tint_full;
    GR_Color c_tint_alpha;

    gr = vs2d_stack_gr(stack);
    tex_id = (GR_TexId*)user_data;

    c_bg.value = GR_COLOR_VALUE_RGBA(20, 24, 34, 255);
    c_panel.value = GR_COLOR_VALUE_RGBA(48, 120, 220, 255);
    c_white.value = GR_COLOR_VALUE_RGBA(255, 255, 255, 255);
    c_diag.value = GR_COLOR_VALUE_RGBA(255, 80, 40, 255);
    c_circle.value = GR_COLOR_VALUE_RGBA(255, 220, 30, 180);
    c_scissor.value = GR_COLOR_VALUE_RGBA(220, 50, 180, 180);
    c_tint_full.value = GR_COLOR_VALUE_RGBA(255, 255, 255, 255);
    c_tint_alpha.value = GR_COLOR_VALUE_RGBA(255, 255, 255, 200);

    gr_clear(gr, c_bg);

    (void)gr_fill_rect(gr, 16, 16, 96, 48, c_panel);
    (void)gr_draw_rect(gr, 14, 14, 100, 52, c_white);
    (void)gr_draw_line(gr, 0, 0, DEMO_W - 1, DEMO_H - 1, c_diag);
    (void)gr_fill_circle(gr, 240, 48, 24, c_circle);

    (void)gr_set_scissor(gr, 128, 72, 96, 64);
    (void)gr_fill_rect(gr, 120, 64, 128, 96, c_scissor);
    (void)gr_clear_scissor(gr);

    if (*tex_id == 0) {
        *tex_id = gr_tex_create(gr,
                                DEMO_TEX_W,
                                DEMO_TEX_H,
                                GR_PIXFMT_RGBA8888,
                                g_checker_rgba,
                                DEMO_TEX_W * 4);
    }

    (void)gr_draw_sprite_ex(gr,
                            *tex_id,
                            168, 92, 96, 64,
                            0, 0, DEMO_TEX_W, DEMO_TEX_H,
                            c_tint_full,
                            0);

    (void)gr_draw_sprite_ex(gr,
                            *tex_id,
                            48, 96, 64, 64,
                            0, 0, DEMO_TEX_W, DEMO_TEX_H,
                            c_tint_alpha,
                            GR_SPRITE_FLIP_X);
}

static int demo_write_ppm(const char *path, const Ren_SoftFB_View *view)
{
    FILE *fp;
    int y;
    int x;

    if (!path || !view || !view->pixels_bgra) {
        return 0;
    }

    fp = fopen(path, "wb");
    if (!fp) {
        return 0;
    }

    fprintf(fp, "P6\n%d %d\n255\n", view->width, view->height);
    for (y = 0; y < view->height; ++y) {
        const unsigned char *row;
        row = (const unsigned char*)view->pixels_bgra + (unsigned long)y * (unsigned long)view->stride_bytes;
        for (x = 0; x < view->width; ++x) {
            const unsigned char *px;
            unsigned char rgb[3];
            px = row + (unsigned long)x * 4UL;
            rgb[0] = px[2];
            rgb[1] = px[1];
            rgb[2] = px[0];
            fwrite(rgb, 1, 3, fp);
        }
    }

    fclose(fp);
    return 1;
}

int main(void)
{
    VS2D_Stack stack;
    VS2D_Config cfg;
    VS2D_Memory mem;
    GR_TexId tex_id;

    tex_id = 0;
    demo_make_checker();

    vs2d_config_init(&cfg);
    cfg.logical_width = DEMO_W;
    cfg.logical_height = DEMO_H;
    cfg.initial_cmd_capacity = 128;
    cfg.initial_cmd_arena_bytes = 12UL * 1024UL;
    cfg.max_textures = 8;

    mem.gr_memory = g_gr_mem;
    mem.gr_memory_size = sizeof(g_gr_mem);
    mem.ren_memory = g_ren_mem;
    mem.ren_memory_size = sizeof(g_ren_mem);
    mem.texture_memory = g_tex_mem;
    mem.texture_memory_size = sizeof(g_tex_mem);

    if (!vs2d_stack_init(&stack, &cfg, &mem)) {
        fprintf(stderr, "vs2d_stack_init failed\n");
        return 1;
    }

    if (vs2d_stack_run_frame(&stack, demo_frame, &tex_id) != GRX_OK) {
        fprintf(stderr, "vs2d_stack_run_frame failed\n");
        vs2d_stack_shutdown(&stack);
        return 2;
    }

    if (!demo_write_ppm("build/demo_vs2d.ppm", vs2d_stack_view(&stack))) {
        fprintf(stderr, "failed to write build/demo_vs2d.ppm\n");
        vs2d_stack_shutdown(&stack);
        return 3;
    }

    vs2d_stack_shutdown(&stack);
    return 0;
}
