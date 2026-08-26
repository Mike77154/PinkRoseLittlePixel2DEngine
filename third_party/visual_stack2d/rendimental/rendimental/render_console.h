/* render_console.h - Frontend para consolas / sistemas embebidos */

#ifndef RENDER_CONSOLE_H
#define RENDER_CONSOLE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "rendimental.h"

typedef struct RenderConsole RenderConsole;

typedef struct RenderConsole_Config {
    int width;
    int height;

    Ren_WindowBackend win_backend; /* p.ej. un backend "dummy" o específico */
    Ren_GfxBackend    gfx_backend; /* p.ej. BACKEND_SOFT_FB */
    int vsync;
} RenderConsole_Config;

RenderConsole *renderconsole_create(const RenderConsole_Config *cfg);
void           renderconsole_destroy(RenderConsole *rc);

void renderconsole_get_size(RenderConsole *rc, int *w, int *h);

void renderconsole_begin_frame(RenderConsole *rc);
void renderconsole_clear(RenderConsole *rc, unsigned long argb);
void renderconsole_draw_rect(RenderConsole *rc,
                             int x, int y, int w, int h,
                             unsigned long argb);
void renderconsole_end_frame(RenderConsole *rc);

struct Ren_Instance *renderconsole_get_instance(RenderConsole *rc);

#ifdef __cplusplus
}
#endif

#endif /* RENDER_CONSOLE_H */
