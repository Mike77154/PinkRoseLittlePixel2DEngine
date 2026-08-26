/* Canonical console presenter backend source. status: public-native | platform: psp | sdk: PSPDEV / PSPSDK */
#include "../../../../rendimental_internal.h"
#include "../../common/rend_console_wave1_pixels.h"

#include <string.h>
#include <stdlib.h>

#if defined(RENDIMENTAL_CONSOLE_USE_PSPSDK)
#include <pspdisplay.h>
#endif

typedef struct Ren_PSPWindow {
    Ren_Window base;
    int width;
    int height;
    int native_width;
    int native_height;
    int native_ready;
    int front_buffer;
    unsigned short *buffers[2];
    const char *profile_name;
    const Ren_SoftFB_View *attached_view;
    Ren_SoftFB_Attach attach;
    unsigned long present_count;
} Ren_PSPWindow;

static void ren__psp_attach(void *user, const Ren_SoftFB_View *view)
{
    Ren_PSPWindow *w = (Ren_PSPWindow*)user;
    if (!w) return;
    w->attached_view = view;
}

static Ren_Window *ren__psp_create(const Ren_WindowDesc *desc)
{
    Ren_PSPWindow *w;
#if defined(RENDIMENTAL_CONSOLE_USE_PSPSDK)
    size_t bytes;
#endif
    int width = 480;
    int height = 272;

    if (desc) {
        if (desc->width > 0) width = desc->width;
        if (desc->height > 0) height = desc->height;
    }

    w = (Ren_PSPWindow*)ren__malloc(sizeof(Ren_PSPWindow));
    if (!w) return 0;
    memset(w, 0, sizeof(*w));
    w->width = width;
    w->height = height;
    w->native_width = 480;
    w->native_height = 272;
    w->profile_name = "PSP";
    w->attach.user = (void*)w;
    w->attach.attach = ren__psp_attach;

#if defined(RENDIMENTAL_CONSOLE_USE_PSPSDK)
    bytes = (size_t)512u * (size_t)w->native_height * sizeof(unsigned short);
    w->buffers[0] = (unsigned short*)malloc(bytes);
    w->buffers[1] = (unsigned short*)malloc(bytes);
    if (!w->buffers[0] || !w->buffers[1]) {
        if (w->buffers[0]) free(w->buffers[0]);
        if (w->buffers[1]) free(w->buffers[1]);
        ren__free(w);
        return 0;
    }
    memset(w->buffers[0], 0, bytes);
    memset(w->buffers[1], 0, bytes);
    sceDisplaySetMode(PSP_DISPLAY_MODE_LCD, w->native_width, w->native_height);
    sceDisplaySetFrameBuf(w->buffers[0], 512, PSP_DISPLAY_PIXEL_FORMAT_565, PSP_DISPLAY_SETBUF_NEXTFRAME);
    w->native_ready = 1;
#endif
    return (Ren_Window*)w;
}

static void ren__psp_destroy(Ren_Window *win)
{
    Ren_PSPWindow *w = (Ren_PSPWindow*)win;
    if (!w) return;
    if (w->buffers[0]) free(w->buffers[0]);
    if (w->buffers[1]) free(w->buffers[1]);
    ren__free(w);
}

static void ren__psp_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_PSPWindow *w = (Ren_PSPWindow*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

static void *ren__psp_get_native_handle(Ren_Window *win)
{
    return (void*)win;
}

static void ren__psp_present(Ren_Window *win)
{
    Ren_PSPWindow *w = (Ren_PSPWindow*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_PSPSDK)
    int back;
#endif
    if (!w || !w->attached_view || !w->attached_view->pixels_bgra) return;

#if defined(RENDIMENTAL_CONSOLE_USE_PSPSDK)
    if (!w->native_ready) return;
    back = w->front_buffer ^ 1;
    ren__wave1_blit_view_rgb565(w->buffers[back],
                                w->native_width,
                                w->native_height,
                                512,
                                w->attached_view);
    sceDisplayWaitVblankStart();
    sceDisplaySetFrameBuf(w->buffers[back], 512, PSP_DISPLAY_PIXEL_FORMAT_565, PSP_DISPLAY_SETBUF_NEXTFRAME);
    w->front_buffer = back;
#endif
    w->present_count++;
}

static void *ren__psp_query_interface(Ren_Window *win, const char *iid)
{
    Ren_PSPWindow *w = (Ren_PSPWindow*)win;
    if (!w || !iid) return 0;
    if (strcmp(iid, REN_IID_SOFTFB_ATTACH) == 0)
        return (void*)&w->attach;
    if (strcmp(iid, REN_IID_PROFILE_NAME) == 0)
        return (void*)w->profile_name;
    return 0;
}

static const Ren_WindowVTable g_psp_vt = {
    ren__psp_create,
    ren__psp_destroy,
    ren__psp_get_client_size,
    ren__psp_get_native_handle,
    ren__psp_present,
    ren__psp_query_interface
};

const Ren_WindowVTable *rendimental_psp_window_vtable(void)
{
    return &g_psp_vt;
}

Ren_Result rendimental_register_psp_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_psp_vt);
}
