/* Canonical console presenter backend source. status: public-native | platform: ps1 | sdk: PSn00bSDK */
#include "../../../../rendimental_internal.h"
#if defined(RENDIMENTAL_CONSOLE_USE_PSN00BSDK)
#include "../../common/rend_console_wave2_psx.h"
#endif

#include <string.h>
#include <stdlib.h>

#if defined(RENDIMENTAL_CONSOLE_USE_PSN00BSDK)
#include <psxgpu.h>

typedef struct Ren_PS1Native {
    DISPENV disp[2];
    DRAWENV draw[2];
    RECT upload_rect[2];
    unsigned short *upload_pixels;
    int front_buffer;
} Ren_PS1Native;
#endif

typedef struct Ren_PS1Window {
    Ren_Window base;
    int width;
    int height;
    int native_width;
    int native_height;
    int native_ready;
    const char *profile_name;
    const Ren_SoftFB_View *attached_view;
    Ren_SoftFB_Attach attach;
    void *native_ctx;
    unsigned long present_count;
} Ren_PS1Window;

static void ren__ps1_attach(void *user, const Ren_SoftFB_View *view)
{
    Ren_PS1Window *w = (Ren_PS1Window*)user;
    if (!w) return;
    w->attached_view = view;
}

static Ren_Window *ren__ps1_create(const Ren_WindowDesc *desc)
{
    Ren_PS1Window *w;
    int width = 320;
    int height = 240;
#if defined(RENDIMENTAL_CONSOLE_USE_PSN00BSDK)
    Ren_PS1Native *native;
#endif

    if (desc) {
        if (desc->width > 0) width = desc->width;
        if (desc->height > 0) height = desc->height;
    }

    w = (Ren_PS1Window*)ren__malloc(sizeof(Ren_PS1Window));
    if (!w) return 0;
    memset(w, 0, sizeof(*w));
    w->width = width;
    w->height = height;
    w->native_width = 320;
    w->native_height = 240;
    w->profile_name = "PS1";
    w->attach.user = (void*)w;
    w->attach.attach = ren__ps1_attach;

#if defined(RENDIMENTAL_CONSOLE_USE_PSN00BSDK)
    native = (Ren_PS1Native*)malloc(sizeof(*native));
    if (!native) {
        ren__free(w);
        return 0;
    }
    memset(native, 0, sizeof(*native));
    native->upload_pixels = (unsigned short*)malloc((size_t)w->native_width * (size_t)w->native_height * sizeof(unsigned short));
    if (!native->upload_pixels) {
        free(native);
        ren__free(w);
        return 0;
    }
    ResetGraph(0);
    SetDefDrawEnv(&native->draw[0], 0, 0, w->native_width, w->native_height);
    SetDefDispEnv(&native->disp[0], 0, 0, w->native_width, w->native_height);
    SetDefDrawEnv(&native->draw[1], 0, w->native_height, w->native_width, w->native_height);
    SetDefDispEnv(&native->disp[1], 0, w->native_height, w->native_width, w->native_height);
    setRGB0(&native->draw[0], 0, 0, 0);
    setRGB0(&native->draw[1], 0, 0, 0);
    native->draw[0].isbg = 1;
    native->draw[1].isbg = 1;
    native->upload_rect[0].x = 0;
    native->upload_rect[0].y = 0;
    native->upload_rect[0].w = (short)w->native_width;
    native->upload_rect[0].h = (short)w->native_height;
    native->upload_rect[1].x = 0;
    native->upload_rect[1].y = (short)w->native_height;
    native->upload_rect[1].w = (short)w->native_width;
    native->upload_rect[1].h = (short)w->native_height;
    PutDispEnv(&native->disp[0]);
    PutDrawEnv(&native->draw[1]);
    SetDispMask(1);
    w->native_ctx = (void*)native;
    w->native_ready = 1;
#endif
    return (Ren_Window*)w;
}

static void ren__ps1_destroy(Ren_Window *win)
{
    Ren_PS1Window *w = (Ren_PS1Window*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_PSN00BSDK)
    Ren_PS1Native *native;
#endif
    if (!w) return;
#if defined(RENDIMENTAL_CONSOLE_USE_PSN00BSDK)
    native = (Ren_PS1Native*)w->native_ctx;
    if (native) {
        SetDispMask(0);
        if (native->upload_pixels) free(native->upload_pixels);
        free(native);
    }
#endif
    ren__free(w);
}

static void ren__ps1_get_client_size(Ren_Window *win, int *out_w, int *out_h)
{
    Ren_PS1Window *w = (Ren_PS1Window*)win;
    if (!w || !out_w || !out_h) return;
    *out_w = w->width;
    *out_h = w->height;
}

static void *ren__ps1_get_native_handle(Ren_Window *win)
{
    Ren_PS1Window *w = (Ren_PS1Window*)win;
    return w ? (w->native_ctx ? w->native_ctx : (void*)w) : 0;
}

static void ren__ps1_present(Ren_Window *win)
{
    Ren_PS1Window *w = (Ren_PS1Window*)win;
#if defined(RENDIMENTAL_CONSOLE_USE_PSN00BSDK)
    Ren_PS1Native *native;
#endif
    if (!w || !w->attached_view || !w->attached_view->pixels_bgra) return;

#if defined(RENDIMENTAL_CONSOLE_USE_PSN00BSDK)
    native = (Ren_PS1Native*)w->native_ctx;
    if (w->native_ready && native && native->upload_pixels) {
        ren__wave2_blit_view_psx1555(native->upload_pixels,
                                     w->native_width,
                                     w->native_height,
                                     w->native_width,
                                     w->attached_view);
        DrawSync(0);
        VSync(0);
        LoadImage(&native->upload_rect[native->front_buffer], (unsigned int*)native->upload_pixels);
        DrawSync(0);
        PutDispEnv(&native->disp[native->front_buffer]);
        PutDrawEnv(&native->draw[native->front_buffer ^ 1]);
        SetDispMask(1);
        native->front_buffer ^= 1;
    }
#endif
    w->present_count++;
}

static void *ren__ps1_query_interface(Ren_Window *win, const char *iid)
{
    Ren_PS1Window *w = (Ren_PS1Window*)win;
    if (!w || !iid) return 0;
    if (strcmp(iid, REN_IID_SOFTFB_ATTACH) == 0)
        return (void*)&w->attach;
    if (strcmp(iid, REN_IID_PROFILE_NAME) == 0)
        return (void*)w->profile_name;
    return 0;
}

static const Ren_WindowVTable g_ps1_vt = {
    ren__ps1_create,
    ren__ps1_destroy,
    ren__ps1_get_client_size,
    ren__ps1_get_native_handle,
    ren__ps1_present,
    ren__ps1_query_interface
};

const Ren_WindowVTable *rendimental_ps1_window_vtable(void)
{
    return &g_ps1_vt;
}

Ren_Result rendimental_register_ps1_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_ps1_vt);
}
