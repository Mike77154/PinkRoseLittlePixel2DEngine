/* render_pc.c - Implementación del frontend PC */

#include "render_pc.h"
#include "rendimental_internal.h"

struct RenderPC {
    Ren_Instance *ren;
};

RenderPC *renderpc_create(const RenderPC_Config *cfg)
{
    RenderPC      *r;
    Ren_InitParams p;

    if (!cfg) return 0;

    r = (RenderPC*)ren__malloc(sizeof(RenderPC));
    if (!r) return 0;

    p.win_backend = cfg->win_backend;
    p.gfx_backend = cfg->gfx_backend;

    p.win_desc.title      = cfg->title;
    p.win_desc.width      = cfg->width;
    p.win_desc.height     = cfg->height;
    p.win_desc.fullscreen = cfg->fullscreen;

    p.gfx_desc.vsync      = cfg->vsync;
    p.gfx_desc.srgb       = 0;
    p.gfx_desc.user_data  = 0;
    p.gfx_desc.ext        = 0;

    r->ren = ren_create(&p);
    if (!r->ren) {
        ren__free(r);
        return 0;
    }

    return r;
}

void renderpc_destroy(RenderPC *r)
{
    if (!r) return;
    if (r->ren) {
        ren_destroy(r->ren);
    }
    ren__free(r);
}

void renderpc_get_size(RenderPC *r, int *w, int *h)
{
    if (!r) return;
    ren_get_client_size(r->ren, w, h);
}

void renderpc_begin_frame(RenderPC *r)
{
    if (!r) return;
    ren_begin_frame(r->ren);
}

void renderpc_clear(RenderPC *r, unsigned long argb)
{
    if (!r) return;
    ren_clear(r->ren, argb);
}

void renderpc_draw_rect(RenderPC *r,
                        int x, int y, int w, int h,
                        unsigned long argb)
{
    if (!r) return;
    ren_draw_rect(r->ren, x, y, w, h, argb);
}

void renderpc_end_frame(RenderPC *r)
{
    if (!r) return;
    ren_end_frame(r->ren);
}

Ren_Instance *renderpc_get_instance(RenderPC *r)
{
    return r ? r->ren : 0;
}
