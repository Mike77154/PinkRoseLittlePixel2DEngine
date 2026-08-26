/* platform_x11.c - X11 platform backend (Linux/BSD, etc.) */

#if !defined(_WIN32) && !defined(__APPLE__) && !defined(HOSTAILE_DISABLE_X11)

#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "hostaile/hostaile_backend.h"

#define HOSTA_X11_MAX_WINDOWS 64

typedef struct X11_WindowState {
    Window win;
    int client_w;
    int client_h;
    int should_close;
} X11_WindowState;

typedef struct X11_PlatformState {
    Display* dpy;
    int screen;
    Atom wm_delete;
    int quit_requested;

    X11_WindowState* windows[HOSTA_X11_MAX_WINDOWS];
    int window_count;
} X11_PlatformState;

static double x11_now_seconds(void)
{
    struct timeval tv;
    gettimeofday(&tv, 0);
    return (double)tv.tv_sec + (double)tv.tv_usec / 1000000.0;
}

static Host_Result x11_init(void** out_platform_state)
{
    X11_PlatformState* ps;

    if (!out_platform_state) return HOSTA_ERROR_ARGUMENT;

    ps = (X11_PlatformState*)malloc(sizeof(X11_PlatformState));
    if (!ps) return HOSTA_ERROR_OUT_OF_MEM;
    memset(ps, 0, sizeof(X11_PlatformState));

    ps->dpy = XOpenDisplay(NULL);
    if (!ps->dpy) {
        free(ps);
        return HOSTA_ERROR_INIT;
    }

    ps->screen = DefaultScreen(ps->dpy);
    ps->wm_delete = XInternAtom(ps->dpy, "WM_DELETE_WINDOW", False);
    ps->quit_requested = 0;
    ps->window_count = 0;

    *out_platform_state = ps;
    return HOSTA_OK;
}

static void x11_shutdown(void* platform_state)
{
    X11_PlatformState* ps = (X11_PlatformState*)platform_state;
    int i;

    if (!ps) return;

    /* Best-effort cleanup of any remaining windows */
    for (i = 0; i < ps->window_count; ++i) {
        if (ps->windows[i]) {
            XDestroyWindow(ps->dpy, ps->windows[i]->win);
            free(ps->windows[i]);
            ps->windows[i] = 0;
        }
    }
    ps->window_count = 0;

    if (ps->dpy) {
        XCloseDisplay(ps->dpy);
        ps->dpy = 0;
    }

    free(ps);
}

static void x11_add_window(X11_PlatformState* ps, X11_WindowState* ws)
{
    if (!ps || !ws) return;
    if (ps->window_count >= HOSTA_X11_MAX_WINDOWS) return;
    ps->windows[ps->window_count++] = ws;
}

static void x11_remove_window(X11_PlatformState* ps, X11_WindowState* ws)
{
    int i, j;
    if (!ps || !ws) return;

    for (i = 0; i < ps->window_count; ++i) {
        if (ps->windows[i] == ws) {
            for (j = i; j < ps->window_count - 1; ++j) {
                ps->windows[j] = ps->windows[j + 1];
            }
            ps->windows[ps->window_count - 1] = 0;
            ps->window_count -= 1;
            return;
        }
    }
}

static X11_WindowState* x11_find_window_state(X11_PlatformState* ps, Window win)
{
    int i;
    if (!ps) return 0;
    for (i = 0; i < ps->window_count; ++i) {
        if (ps->windows[i] && ps->windows[i]->win == win) return ps->windows[i];
    }
    return 0;
}

static Host_Result x11_window_create(void* platform_state,
                                    const Host_WindowDesc* desc,
                                    void** out_window_state)
{
    X11_PlatformState* ps = (X11_PlatformState*)platform_state;
    X11_WindowState* ws;
    int w, h;
    const char* title;
    Window root;
    unsigned long white, black;

    if (!ps || !desc || !out_window_state) return HOSTA_ERROR_ARGUMENT;

    if (ps->window_count >= HOSTA_X11_MAX_WINDOWS) return HOSTA_ERROR_OUT_OF_MEM;

    ws = (X11_WindowState*)malloc(sizeof(X11_WindowState));
    if (!ws) return HOSTA_ERROR_OUT_OF_MEM;
    memset(ws, 0, sizeof(X11_WindowState));

    w = (desc->width  > 0) ? desc->width  : 640;
    h = (desc->height > 0) ? desc->height : 480;
    title = desc->title ? desc->title : "HostAile";

    root = RootWindow(ps->dpy, ps->screen);
    white = WhitePixel(ps->dpy, ps->screen);
    black = BlackPixel(ps->dpy, ps->screen);

    ws->win = XCreateSimpleWindow(ps->dpy, root, 0, 0, (unsigned int)w, (unsigned int)h, 1, black, white);
    ws->client_w = w;
    ws->client_h = h;
    ws->should_close = 0;

    XStoreName(ps->dpy, ws->win, title);

    XSelectInput(ps->dpy, ws->win,
        ExposureMask |
        KeyPressMask | KeyReleaseMask |
        ButtonPressMask | ButtonReleaseMask |
        PointerMotionMask |
        StructureNotifyMask
    );

    XSetWMProtocols(ps->dpy, ws->win, &ps->wm_delete, 1);

    if (desc->visible) {
        XMapWindow(ps->dpy, ws->win);
    }

    XFlush(ps->dpy);

    x11_add_window(ps, ws);

    *out_window_state = ws;
    return HOSTA_OK;
}

static void x11_window_destroy(void* platform_state, void* window_state)
{
    X11_PlatformState* ps = (X11_PlatformState*)platform_state;
    X11_WindowState* ws = (X11_WindowState*)window_state;

    if (!ps || !ws) return;

    x11_remove_window(ps, ws);

    if (ws->win) {
        XDestroyWindow(ps->dpy, ws->win);
        XFlush(ps->dpy);
        ws->win = 0;
    }

    free(ws);

    if (ps->window_count <= 0) {
        ps->quit_requested = 1;
    }
}

static Host_Result x11_window_set_title(void* platform_state, void* window_state, const char* title)
{
    X11_PlatformState* ps = (X11_PlatformState*)platform_state;
    X11_WindowState* ws = (X11_WindowState*)window_state;

    if (!ps || !ws || !title) return HOSTA_ERROR_ARGUMENT;
    XStoreName(ps->dpy, ws->win, title);
    XFlush(ps->dpy);
    return HOSTA_OK;
}

static void x11_window_get_client_size(void* platform_state, void* window_state, int* out_w, int* out_h)
{
    X11_PlatformState* ps = (X11_PlatformState*)platform_state;
    X11_WindowState* ws = (X11_WindowState*)window_state;
    XWindowAttributes attr;

    if (!ps || !ws || !out_w || !out_h) return;

    /* Use cached size; refresh via XGetWindowAttributes to be safe. */
    if (XGetWindowAttributes(ps->dpy, ws->win, &attr)) {
        ws->client_w = attr.width;
        ws->client_h = attr.height;
    }

    *out_w = ws->client_w;
    *out_h = ws->client_h;
}

static int x11_window_should_close(void* platform_state, void* window_state)
{
    (void)platform_state;
    if (!window_state) return 1;
    return ((X11_WindowState*)window_state)->should_close ? 1 : 0;
}

static Host_Result x11_window_query(void* platform_state, void* window_state, HostA_U32 iid, Host_NativeHandle* out)
{
    X11_PlatformState* ps = (X11_PlatformState*)platform_state;
    X11_WindowState* ws = (X11_WindowState*)window_state;

    if (!ps || !ws || !out) return HOSTA_ERROR_ARGUMENT;

    out->ptr = 0;
    out->uptr = 0;

    if (iid == HOSTA_IID_NATIVE_WINDOW || iid == HOSTA_IID_X11_WINDOW) {
        out->uptr = (HostA_UPTR)ws->win;
        return HOSTA_OK;
    }

    if (iid == HOSTA_IID_NATIVE_DISPLAY || iid == HOSTA_IID_X11_DISPLAY) {
        out->ptr = (void*)ps->dpy;
        out->uptr = (HostA_UPTR)ps->dpy;
        return HOSTA_OK;
    }

    return HOSTA_ERROR_UNSUPPORTED;
}

static Host_Result x11_query(void* platform_state, HostA_U32 iid, Host_NativeHandle* out)
{
    X11_PlatformState* ps = (X11_PlatformState*)platform_state;

    if (!ps || !out) return HOSTA_ERROR_ARGUMENT;
    out->ptr = 0;
    out->uptr = 0;

    if (iid == HOSTA_IID_NATIVE_DISPLAY || iid == HOSTA_IID_X11_DISPLAY) {
        out->ptr = (void*)ps->dpy;
        out->uptr = (HostA_UPTR)ps->dpy;
        return HOSTA_OK;
    }

    return HOSTA_ERROR_UNSUPPORTED;
}

static int x11_poll_events(void* platform_state)
{
    X11_PlatformState* ps = (X11_PlatformState*)platform_state;
    XEvent ev;

    if (!ps) return 1;

    while (XPending(ps->dpy) > 0) {
        XNextEvent(ps->dpy, &ev);

        switch (ev.type) {
            case ClientMessage:
                if ((Atom)ev.xclient.data.l[0] == ps->wm_delete) {
                    X11_WindowState* ws = x11_find_window_state(ps, ev.xclient.window);
                    if (ws) ws->should_close = 1;
                }
                break;

            case DestroyNotify:
            {
                X11_WindowState* ws2 = x11_find_window_state(ps, ev.xdestroywindow.window);
                if (ws2) {
                    ws2->should_close = 1;
                }
            } break;

            case ConfigureNotify:
            {
                X11_WindowState* ws3 = x11_find_window_state(ps, ev.xconfigure.window);
                if (ws3) {
                    ws3->client_w = ev.xconfigure.width;
                    ws3->client_h = ev.xconfigure.height;
                }
            } break;

            default:
                break;
        }
    }

    if (ps->window_count <= 0) ps->quit_requested = 1;
    return ps->quit_requested ? 1 : 0;
}

static double x11_time_seconds(void* platform_state)
{
    (void)platform_state;
    return x11_now_seconds();
}

static void x11_sleep_milliseconds(void* platform_state, int ms)
{
    (void)platform_state;
    if (ms <= 0) return;
    usleep((unsigned int)ms * 1000u);
}

static const Host_PlatformVTable g_x11_vt = {
    "x11",
    x11_init,
    x11_shutdown,
    x11_window_create,
    x11_window_destroy,
    x11_window_set_title,
    x11_window_get_client_size,
    x11_window_should_close,
    x11_window_query,
    x11_query,
    x11_poll_events,
    x11_time_seconds,
    x11_sleep_milliseconds
};

void hostaile_register_platform_x11(void)
{
    host_register_platform_backend(&g_x11_vt);
}

#else
#include "hostaile/hostaile_backend.h"
void hostaile_register_platform_x11(void) { }
#endif
