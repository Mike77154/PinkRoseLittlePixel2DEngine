/* demo_sw_ppm.c - ejemplo mínimo (backend software) */

#include "../gr_apix.h"
#include "../backends/PC/portable/gr_backend_portable.h"

#include <stdlib.h>
#include <string.h>

static void make_checker_rgba(unsigned char *dst, int w, int h, int stride_bytes)
{
    int y;
    for (y = 0; y < h; ++y)
    {
        int x;
        unsigned char *row = dst + y * stride_bytes;
        for (x = 0; x < w; ++x)
        {
            int cell = ((x >> 3) ^ (y >> 3)) & 1;
            unsigned char r = cell ? 230 : 40;
            unsigned char g = cell ? 230 : 40;
            unsigned char b = cell ? 255 : 80;
            unsigned char a = 255;

            row[x * 4 + 0] = r;
            row[x * 4 + 1] = g;
            row[x * 4 + 2] = b;
            row[x * 4 + 3] = a;
        }
    }
}

int main(void)
{
    const gr_num W = 320, H = 200;
    gr_unum *fb = (gr_unum*)calloc((size_t)W * (size_t)H, sizeof(gr_unum));
    GR_SWBackend sw;
    GR_Context *ctx;

    if (!fb) return 1;

    gr_sw_backend_init(&sw, W, H, fb, (int)W);

    /* Creamos un contexto usando el backend SW y caps explícitas (Tier-aware) */
    {
        GR_ContextConfig cfg;
        memset(&cfg, 0, sizeof(cfg));
        cfg.width = W;
        cfg.height = H;
        cfg.submit = gr_backend_sw();
        cfg.user_data = &sw;
        cfg.get_caps = gr_sw_backend_get_caps;
        cfg.caps = 0;
        cfg.fallback_policy = GR_FALLBACK_AUTO;
        cfg.initial_cmd_capacity = 256;
        cfg.initial_arena_capacity = 4096u;
        ctx = gr_create_context_ex(&cfg);
    }

    if (!ctx) { free(fb); return 2; }

    /* Fondo */
    gr_clear(ctx, (GR_Color){ GR_COLOR_VALUE_RGBA(20, 20, 28, 255) });

    /* UI: scissor */
    gr_set_scissor(ctx, 24, 24, 272, 152);

    /* Panel */
    gr_fill_rect(ctx, 24, 24, 272, 152, (GR_Color){ GR_COLOR_VALUE_RGBA(35, 35, 45, 255) });
    gr_draw_rect(ctx, 24, 24, 272, 152, (GR_Color){ GR_COLOR_VALUE_RGBA(90, 90, 110, 255) });

    /* Textura checker (RGBA8888) y sprite */
    {
        const int TW = 64, TH = 64;
        unsigned char *pix = (unsigned char*)malloc((size_t)TW * (size_t)TH * 4u);
        GR_TexId tex;

        if (pix)
        {
            make_checker_rgba(pix, TW, TH, TW * 4);
            tex = gr_tex_create(ctx, TW, TH, GR_PIXFMT_RGBA8888, pix, TW * 4);

            gr_set_blend(ctx, GR_BLEND_ALPHA);

            /* sprite escalado */
            gr_draw_sprite_ex(ctx, tex,
                              60, 50, 200, 120,
                              0, 0, TW, TH,
                              (GR_Color){ GR_COLOR_VALUE_RGBA(255, 255, 255, 255) },
                              0);

            /* etiqueta */
            gr_draw_text(ctx, "sprite + scissor + alpha", 36, 32, (GR_Color){ GR_COLOR_VALUE_RGBA(230, 230, 240, 255) });

            gr_tex_destroy(ctx, tex);
            free(pix);
        }
    }

    gr_clear_scissor(ctx);

    /* Otros primitivos fuera del scissor */
    gr_draw_line(ctx, 0, 0, W - 1, H - 1, (GR_Color){ GR_COLOR_VALUE_RGBA(255, 0, 0, 255) });

    gr_present(ctx);

    gr_sw_write_ppm(&sw, "out.ppm");

    gr_destroy_context(ctx);
    gr_sw_backend_shutdown(&sw);
    free(fb);
    return 0;
}
