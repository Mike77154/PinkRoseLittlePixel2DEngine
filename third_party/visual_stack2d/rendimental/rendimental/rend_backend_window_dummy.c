/* rend_backend_window_dummy.c - Backend de ventana "dummy" (headless)
 *
 * ✅ Útil para consola/embedded o para tests.
 * ✅ No depende de nada del SO.
 *
 * C89 compatible.
 */

#include "rendimental_internal.h"

typedef struct Ren_Window_Dummy {
    Ren_Window base;
    int width;
    int height;
} Ren_Window_Dummy;

static Ren_Window *dummy_create(const Ren_WindowDesc *desc)
{
    Ren_Window_Dummy *w;
    int width = 640;
    int height = 480;

    if (desc) {
        if (desc->width  > 0) width  = desc->width;
        if (desc->height > 0) height = desc->height;
    }

    w = (Ren_Window_Dummy*)ren__malloc(sizeof(Ren_Window_Dummy));
    if (!w) return 0;

    w->base.vt = 0;
    w->base.impl = 0;
    w->width = width;
    w->height = height;

    return (Ren_Window*)w;
}

static void dummy_destroy(Ren_Window *win)
{
    Ren_Window_Dummy *w = (Ren_Window_Dummy*)win;
    if (!w) return;
    ren__free(w);
}

static void dummy_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_Window_Dummy *w = (Ren_Window_Dummy*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

static void *dummy_get_native_handle(Ren_Window *win)
{
    (void)win;
    return 0;
}

static void dummy_present(Ren_Window *win)
{
    (void)win;
}

static void *dummy_query_interface(Ren_Window *win, const char *iid)
{
    (void)win;
    (void)iid;
    return 0;
}

static const Ren_WindowVTable g_dummy_vt = {
    dummy_create,
    dummy_destroy,
    dummy_get_client_size,
    dummy_get_native_handle,
    dummy_present,
    dummy_query_interface
};

const Ren_WindowVTable *rendimental_dummy_window_vtable(void)
{
    return &g_dummy_vt;
}
