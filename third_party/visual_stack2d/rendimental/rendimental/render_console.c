/* render_console.c - Frontend para consolas / sistemas embebidos
 * C89 compatible.
 */

#include "render_console.h"
#include "rendimental_internal.h"

struct RenderConsole {
    Ren_Instance *ren;
};

RenderConsole *renderconsole_create(const RenderConsole_Config *cfg)
{
    RenderConsole *r;
    Ren_InitParams p;

    if (!cfg) return 0;

    r = (RenderConsole*)ren__malloc(sizeof(RenderConsole));
    if (!r) return 0;

    p.win_backend = cfg->win_backend;
    p.gfx_backend = cfg->gfx_backend;

    p.win_desc.title = "Console";
    p.win_desc.width = cfg->width;
    p.win_desc.height = cfg->height;
    p.win_desc.fullscreen = 0;

    p.gfx_desc.vsync = cfg->vsync;
    p.gfx_desc.srgb = 0;
    p.gfx_desc.user_data = 0;
    p.gfx_desc.ext = 0;

    r->ren = ren_create(&p);
    if (!r->ren) {
        ren__free(r);
        return 0;
    }

    return r;
}

void renderconsole_destroy(RenderConsole *rc)
{
    if (!rc) return;
    if (rc->ren) ren_destroy(rc->ren);
    ren__free(rc);
}

void renderconsole_get_size(RenderConsole *rc, int *w, int *h)
{
    if (!rc) return;
    ren_get_client_size(rc->ren, w, h);
}

void renderconsole_begin_frame(RenderConsole *rc)
{
    if (!rc) return;
    ren_begin_frame(rc->ren);
}

void renderconsole_clear(RenderConsole *rc, unsigned long argb)
{
    if (!rc) return;
    ren_clear(rc->ren, argb);
}

void renderconsole_draw_rect(RenderConsole *rc,
                             int x, int y, int w, int h,
                             unsigned long argb)
{
    if (!rc) return;
    ren_draw_rect(rc->ren, x, y, w, h, argb);
}

void renderconsole_end_frame(RenderConsole *rc)
{
    if (!rc) return;
    ren_end_frame(rc->ren);
}

Ren_Instance *renderconsole_get_instance(RenderConsole *rc)
{
    return rc ? rc->ren : 0;
}
