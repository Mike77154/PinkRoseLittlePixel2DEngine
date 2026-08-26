#include "rend_profiled_window.h"

#include <string.h>

typedef struct Ren_ProfiledWindow {
    Ren_Window base;
    int width;
    int height;
    const char *profile_name;
    void *native;
    const Ren_SoftFB_View *attached_view;
    Ren_SoftFB_Attach attach;
} Ren_ProfiledWindow;

static void ren__profiled_window_attach(void *user, const Ren_SoftFB_View *view)
{
    Ren_ProfiledWindow *w = (Ren_ProfiledWindow*)user;
    if (!w) return;
    w->attached_view = view;
}

Ren_Window *ren_profiled_window_create(const Ren_ProfiledWindowConfig *cfg,
                                       const Ren_WindowDesc *desc)
{
    Ren_ProfiledWindow *w;
    int width = 640;
    int height = 480;

    if (cfg) {
        if (cfg->default_width > 0) width = cfg->default_width;
        if (cfg->default_height > 0) height = cfg->default_height;
    }
    if (desc) {
        if (desc->width > 0) width = desc->width;
        if (desc->height > 0) height = desc->height;
    }

    w = (Ren_ProfiledWindow*)ren__malloc(sizeof(Ren_ProfiledWindow));
    if (!w) return 0;
    memset(w, 0, sizeof(*w));
    w->width = width;
    w->height = height;
    w->profile_name = (cfg && cfg->profile_name) ? cfg->profile_name : "profiled";
    w->native = cfg ? cfg->native : 0;
    w->attach.user = (void*)w;
    w->attach.attach = ren__profiled_window_attach;
    return (Ren_Window*)w;
}

void ren_profiled_window_destroy(Ren_Window *win)
{
    if (!win) return;
    ren__free(win);
}

void ren_profiled_window_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_ProfiledWindow *w = (Ren_ProfiledWindow*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

void *ren_profiled_window_get_native_handle(Ren_Window *win)
{
    Ren_ProfiledWindow *w = (Ren_ProfiledWindow*)win;
    return w ? w->native : 0;
}

void ren_profiled_window_present(Ren_Window *win)
{
    (void)win;
}

void *ren_profiled_window_query_interface(Ren_Window *win, const char *iid)
{
    Ren_ProfiledWindow *w = (Ren_ProfiledWindow*)win;
    if (!w || !iid) return 0;
    if (strcmp(iid, REN_IID_SOFTFB_ATTACH) == 0)
        return (void*)&w->attach;
    if (strcmp(iid, REN_IID_PROFILE_NAME) == 0)
        return (void*)w->profile_name;
    return 0;
}
