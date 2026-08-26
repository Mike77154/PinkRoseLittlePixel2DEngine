/* hostaile_core.c - core API dispatch */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "hostaile/hostaile.h"
#include "hostaile/hostaile_backend.h"

/* Builtin registration (compiled conditionally). */
void hostaile_register_builtin_backends(void);

/* ------------------------------------------------------------------------- */
/* Global state                                                               */
/* ------------------------------------------------------------------------- */

typedef struct Host_GlobalState {
    int initialized;

    const Host_PlatformVTable* plat_vt;
    void* plat_state;

    char last_error[256];
} Host_GlobalState;

static Host_GlobalState g_hosta;

static void hosta_set_error(const char* msg)
{
    if (!msg) msg = "unknown error";
    /* strncpy is fine; ensure null-terminated */
    strncpy(g_hosta.last_error, msg, sizeof(g_hosta.last_error) - 1);
    g_hosta.last_error[sizeof(g_hosta.last_error) - 1] = '\0';
}

static void hosta_set_errorf(const char* fmt, const char* a, const char* b)
{
    /* minimal formatter: supports two %s max */
    if (!fmt) {
        hosta_set_error("unknown error");
        return;
    }
    /* snprintf is widely available; if not, fallback. */
#if defined(_MSC_VER)
    _snprintf(g_hosta.last_error, sizeof(g_hosta.last_error) - 1, fmt, a, b);
#else
    snprintf(g_hosta.last_error, sizeof(g_hosta.last_error) - 1, fmt, a, b);
#endif
    g_hosta.last_error[sizeof(g_hosta.last_error) - 1] = '\0';
}

const char* host_get_last_error(void)
{
    if (!g_hosta.last_error[0]) return "";
    return g_hosta.last_error;
}

/* ------------------------------------------------------------------------- */
/* Internal helpers                                                           */
/* ------------------------------------------------------------------------- */

static const char* hosta_default_platform_backend_name(void)
{
#if defined(_WIN32)
    return "win32";
#elif defined(__APPLE__)
    return "cocoa";
#else
    /* On Linux/BSD we default to X11 (Wayland can be enabled and selected explicitly). */
    return "x11";
#endif
}

static const char* hosta_select_default_gfx_backend(const char* platform_name)
{
    /* Choose the best available backend that is registered.
     * This is intentionally conservative and can be overridden per call.
     */
    if (!platform_name) platform_name = "";

    if (strcmp(platform_name, "win32") == 0) {
        if (host_find_gfx_backend("win32_d3d9")) return "win32_d3d9";
        if (host_find_gfx_backend("win32_wgl"))  return "win32_wgl";
        if (host_find_gfx_backend("win32_gdi"))  return "win32_gdi";
        if (host_find_gfx_backend("null"))       return "null";
        return 0;
    }

    if (strcmp(platform_name, "x11") == 0) {
        if (host_find_gfx_backend("x11_glx")) return "x11_glx";
        if (host_find_gfx_backend("x11_egl")) return "x11_egl";
        if (host_find_gfx_backend("x11_sw"))  return "x11_sw";
        if (host_find_gfx_backend("null"))    return "null";
        return 0;
    }

    if (strcmp(platform_name, "wayland") == 0) {
        if (host_find_gfx_backend("wayland_egl")) return "wayland_egl";
        if (host_find_gfx_backend("null"))        return "null";
        return 0;
    }

    if (strcmp(platform_name, "cocoa") == 0) {
        if (host_find_gfx_backend("cocoa_metal"))  return "cocoa_metal";
        if (host_find_gfx_backend("cocoa_opengl")) return "cocoa_opengl";
        if (host_find_gfx_backend("null"))         return "null";
        return 0;
    }

    if (strcmp(platform_name, "headless") == 0) {
        if (host_find_gfx_backend("null")) return "null";
        return 0;
    }

    /* Unknown platform */
    if (host_find_gfx_backend("null")) return "null";
    return 0;
}

/* ------------------------------------------------------------------------- */
/* Public API                                                                 */
/* ------------------------------------------------------------------------- */

Host_Result host_init_ex(const Host_InitDesc* desc)
{
    const char* plat_name;
    const Host_PlatformVTable* vt;
    void* plat_state;
    Host_Result r;
    int reg_builtin;

    if (g_hosta.initialized) return HOSTA_OK;

    reg_builtin = 1;
    plat_name = 0;

    if (desc) {
        plat_name = desc->platform_backend;
        reg_builtin = desc->register_builtin_backends;
    }

    if (!plat_name || strcmp(plat_name, "auto") == 0) {
        plat_name = hosta_default_platform_backend_name();
    }

    if (reg_builtin) {
        hostaile_register_builtin_backends();
    }

    vt = host_find_platform_backend(plat_name);
    if (!vt) {
        hosta_set_errorf("platform backend not found: %s", plat_name, "");
        return HOSTA_ERROR_BACKEND;
    }

    plat_state = 0;
    r = vt->init ? vt->init(&plat_state) : HOSTA_ERROR_BACKEND;
    if (r != HOSTA_OK) {
        hosta_set_errorf("platform backend init failed: %s", plat_name, "");
        return r;
    }

    g_hosta.plat_vt = vt;
    g_hosta.plat_state = plat_state;
    g_hosta.initialized = 1;

    hosta_set_error("");

    return HOSTA_OK;
}

Host_Result host_init(void)
{
    return host_init_ex(0);
}

void host_shutdown(void)
{
    if (!g_hosta.initialized) return;

    if (g_hosta.plat_vt && g_hosta.plat_vt->shutdown) {
        g_hosta.plat_vt->shutdown(g_hosta.plat_state);
    }

    g_hosta.plat_vt = 0;
    g_hosta.plat_state = 0;
    g_hosta.initialized = 0;
}

struct Host_Window {
    const Host_PlatformVTable* plat_vt;
    void* plat_state;
    void* window_state;

    int cached_w;
    int cached_h;
    int should_close;
};

Host_Window* host_window_create(const Host_WindowDesc* desc)
{
    Host_Window* w;
    Host_Result r;
    void* win_state;

    if (!g_hosta.initialized) {
        if (host_init() != HOSTA_OK) return 0;
    }

    if (!desc) {
        hosta_set_error("host_window_create: desc is NULL");
        return 0;
    }

    if (!g_hosta.plat_vt || !g_hosta.plat_vt->window_create) {
        hosta_set_error("platform backend missing window_create");
        return 0;
    }

    w = (Host_Window*)malloc(sizeof(Host_Window));
    if (!w) {
        hosta_set_error("out of memory");
        return 0;
    }

    memset(w, 0, sizeof(Host_Window));

    w->plat_vt = g_hosta.plat_vt;
    w->plat_state = g_hosta.plat_state;
    w->cached_w = desc->width;
    w->cached_h = desc->height;
    w->should_close = 0;

    win_state = 0;
    r = w->plat_vt->window_create(w->plat_state, desc, &win_state);
    if (r != HOSTA_OK) {
        free(w);
        hosta_set_error("platform window_create failed");
        return 0;
    }

    w->window_state = win_state;

    /* refresh size */
    if (w->plat_vt->window_get_client_size) {
        w->plat_vt->window_get_client_size(w->plat_state, w->window_state, &w->cached_w, &w->cached_h);
    }

    return w;
}

void host_window_destroy(Host_Window* w)
{
    if (!w) return;

    if (w->plat_vt && w->plat_vt->window_destroy) {
        w->plat_vt->window_destroy(w->plat_state, w->window_state);
    }

    free(w);
}

void host_window_get_client_size(Host_Window* w, int* out_w, int* out_h)
{
    int cw, ch;

    if (!w || !out_w || !out_h) return;

    cw = w->cached_w;
    ch = w->cached_h;

    if (w->plat_vt && w->plat_vt->window_get_client_size) {
        w->plat_vt->window_get_client_size(w->plat_state, w->window_state, &cw, &ch);
        w->cached_w = cw;
        w->cached_h = ch;
    }

    *out_w = cw;
    *out_h = ch;
}

int host_window_should_close(Host_Window* w)
{
    if (!w) return 1;

    if (w->plat_vt && w->plat_vt->window_should_close) {
        return w->plat_vt->window_should_close(w->plat_state, w->window_state) ? 1 : 0;
    }

    /* Fallback: if backend does not implement it, rely on cached flag (never set by default). */
    return w->should_close ? 1 : 0;
}

Host_Result host_window_set_title(Host_Window* w, const char* title)
{
    if (!w || !title) return HOSTA_ERROR_ARGUMENT;
    if (!w->plat_vt || !w->plat_vt->window_set_title) return HOSTA_ERROR_UNSUPPORTED;
    return w->plat_vt->window_set_title(w->plat_state, w->window_state, title);
}

void* host_window_get_native_handle(Host_Window* w)
{
    Host_NativeHandle h;
    if (!w) return 0;
    if (host_window_query(w, HOSTA_IID_NATIVE_WINDOW, &h) != HOSTA_OK)
        return 0;

    if (h.ptr) return h.ptr;
    return (void*)(HostA_UPTR)h.uptr;
}

Host_Result host_window_query(Host_Window* w, HostA_U32 iid, Host_NativeHandle* out)
{
    if (!w || !out) return HOSTA_ERROR_ARGUMENT;
    if (!w->plat_vt || !w->plat_vt->window_query) return HOSTA_ERROR_UNSUPPORTED;
    return w->plat_vt->window_query(w->plat_state, w->window_state, iid, out);
}

int host_poll_events(void)
{
    if (!g_hosta.initialized) return 1;
    if (!g_hosta.plat_vt || !g_hosta.plat_vt->poll_events) return 0;
    return g_hosta.plat_vt->poll_events(g_hosta.plat_state) ? 1 : 0;
}

void host_sleep_milliseconds(int ms)
{
    if (!g_hosta.initialized) return;
    if (!g_hosta.plat_vt || !g_hosta.plat_vt->sleep_milliseconds) return;
    g_hosta.plat_vt->sleep_milliseconds(g_hosta.plat_state, ms);
}

double host_time_seconds(void)
{
    if (!g_hosta.initialized) return 0.0;
    if (!g_hosta.plat_vt || !g_hosta.plat_vt->time_seconds) return 0.0;
    return g_hosta.plat_vt->time_seconds(g_hosta.plat_state);
}

/* ------------------------------------------------------------------------- */
/* Gfx                                                                        */
/* ------------------------------------------------------------------------- */

struct Host_Gfx {
    const Host_GfxVTable* vt;
    void* gfx_state;
    Host_Window* owner_window;
};

Host_Gfx* host_gfx_create(Host_Window* w, const Host_GfxDesc* desc)
{
    Host_Gfx* g;
    const char* backend_name;
    const Host_GfxVTable* vt;
    Host_GfxDesc tmp_desc;
    void* gfx_state;
    Host_Result r;

    if (!w) return 0;
    if (!g_hosta.initialized) return 0;

    /* Make a local desc copy so we can default fields. */
    memset(&tmp_desc, 0, sizeof(tmp_desc));
    if (desc) tmp_desc = *desc;

    backend_name = tmp_desc.backend;
    if (!backend_name || strcmp(backend_name, "auto") == 0) {
        backend_name = hosta_select_default_gfx_backend(w->plat_vt ? w->plat_vt->name : "");
        tmp_desc.backend = backend_name;
    }

    if (!backend_name) {
        hosta_set_error("no suitable gfx backend registered");
        return 0;
    }

    vt = host_find_gfx_backend(backend_name);
    if (!vt) {
        hosta_set_errorf("gfx backend not found: %s", backend_name, "");
        return 0;
    }

    g = (Host_Gfx*)malloc(sizeof(Host_Gfx));
    if (!g) {
        hosta_set_error("out of memory");
        return 0;
    }
    memset(g, 0, sizeof(Host_Gfx));

    gfx_state = 0;
    r = vt->create ? vt->create(w, &tmp_desc, &gfx_state) : HOSTA_ERROR_BACKEND;
    if (r != HOSTA_OK) {
        free(g);
        hosta_set_error("gfx backend create failed");
        return 0;
    }

    g->vt = vt;
    g->gfx_state = gfx_state;
    g->owner_window = w;

    return g;
}

void host_gfx_destroy(Host_Gfx* g)
{
    if (!g) return;
    if (g->vt && g->vt->destroy) {
        g->vt->destroy(g->gfx_state);
    }
    free(g);
}

Host_Result host_gfx_resize(Host_Gfx* g, int w, int h)
{
    if (!g || !g->vt) return HOSTA_ERROR_ARGUMENT;
    if (!g->vt->resize) return HOSTA_ERROR_UNSUPPORTED;
    return g->vt->resize(g->gfx_state, w, h);
}

Host_Result host_gfx_make_current(Host_Gfx* g)
{
    if (!g || !g->vt) return HOSTA_ERROR_ARGUMENT;
    if (!g->vt->make_current) return HOSTA_OK; /* no-op */
    return g->vt->make_current(g->gfx_state);
}

Host_Result host_gfx_present(Host_Gfx* g)
{
    if (!g || !g->vt) return HOSTA_ERROR_ARGUMENT;
    if (!g->vt->present) return HOSTA_ERROR_UNSUPPORTED;
    return g->vt->present(g->gfx_state);
}

Host_Result host_gfx_lock_pixels(Host_Gfx* g, Host_PixelBuffer* out)
{
    if (!g || !g->vt || !out) return HOSTA_ERROR_ARGUMENT;
    if (!g->vt->lock_pixels) return HOSTA_ERROR_UNSUPPORTED;
    return g->vt->lock_pixels(g->gfx_state, out);
}

void host_gfx_unlock_pixels(Host_Gfx* g)
{
    if (!g || !g->vt) return;
    if (g->vt->unlock_pixels) g->vt->unlock_pixels(g->gfx_state);
}

Host_Result host_gfx_query(Host_Gfx* g, HostA_U32 iid, Host_NativeHandle* out)
{
    if (!g || !g->vt || !out) return HOSTA_ERROR_ARGUMENT;
    if (!g->vt->query) return HOSTA_ERROR_UNSUPPORTED;
    return g->vt->query(g->gfx_state, iid, out);
}
