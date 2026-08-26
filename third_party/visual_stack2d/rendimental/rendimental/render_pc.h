/* render_pc.h - Frontend para juegos en PC (Win/Linux/Mac) */

#ifndef RENDER_PC_H
#define RENDER_PC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "rendimental.h"

typedef struct RenderPC RenderPC;

/* Config específica para PC */
typedef struct RenderPC_Config {
    const char      *title;
    int              width;
    int              height;
    int              fullscreen;
    int              vsync;

    Ren_WindowBackend win_backend; /* p.ej. REN_WIN_BACKEND_HOWM89 */
    Ren_GfxBackend    gfx_backend; /* p.ej. REN_GFX_BACKEND_GRAPIX_GL */
} RenderPC_Config;

RenderPC *renderpc_create(const RenderPC_Config *cfg);
void      renderpc_destroy(RenderPC *r);

void renderpc_get_size(RenderPC *r, int *w, int *h);

void renderpc_begin_frame(RenderPC *r);
void renderpc_clear(RenderPC *r, unsigned long argb);
void renderpc_draw_rect(RenderPC *r,
                        int x, int y, int w, int h,
                        unsigned long argb);
void renderpc_end_frame(RenderPC *r);

/* Si algún día quieres acceso directo a Ren_Instance: */
struct Ren_Instance *renderpc_get_instance(RenderPC *r);

#ifdef __cplusplus
}
#endif

#endif /* RENDER_PC_H */
