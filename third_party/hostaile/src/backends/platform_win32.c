/* platform_win32.c - Win32 platform backend (windows.h only) */

#if defined(_WIN32)

#include <windows.h>
#include <stdlib.h>
#include <string.h>

#include "hostaile/hostaile_backend.h"

typedef struct Win32_PlatformState {
    HINSTANCE hinst;
    ATOM      class_atom;
    char      class_name[64];
    int       quit_requested;
    int       window_count;

    LARGE_INTEGER qpc_freq;
    LARGE_INTEGER qpc_start;
} Win32_PlatformState;

typedef struct Win32_WindowState {
    Win32_PlatformState* ps;
    HWND hwnd;
    int  client_w;
    int  client_h;
    int  should_close;
} Win32_WindowState;

static void win32_update_client_size(Win32_WindowState* ws)
{
    RECT rc;
    if (!ws || !ws->hwnd) return;
    GetClientRect(ws->hwnd, &rc);
    ws->client_w = (int)(rc.right - rc.left);
    ws->client_h = (int)(rc.bottom - rc.top);
}

static LRESULT CALLBACK hostaile_win32_wndproc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    Win32_WindowState* ws;

#if defined(_WIN64)
    ws = (Win32_WindowState*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
#else
    ws = (Win32_WindowState*)GetWindowLong(hwnd, GWL_USERDATA);
#endif

    switch (msg) {
        case WM_CLOSE:
            if (ws) {
                ws->should_close = 1;
            }
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            if (ws && ws->ps) {
                ws->ps->window_count -= 1;
                if (ws->ps->window_count <= 0) {
                    PostQuitMessage(0);
                }
            }
            return 0;

        case WM_SIZE:
            if (ws) {
                ws->client_w = (int)LOWORD(lParam);
                ws->client_h = (int)HIWORD(lParam);
            }
            return 0;

        default:
            break;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

static Host_Result win32_init(void** out_platform_state)
{
    Win32_PlatformState* ps;
    WNDCLASSEXA wc;

    if (!out_platform_state) return HOSTA_ERROR_ARGUMENT;

    ps = (Win32_PlatformState*)malloc(sizeof(Win32_PlatformState));
    if (!ps) return HOSTA_ERROR_OUT_OF_MEM;

    memset(ps, 0, sizeof(Win32_PlatformState));

    ps->hinst = GetModuleHandleA(NULL);
    ps->quit_requested = 0;
    ps->window_count = 0;

    QueryPerformanceFrequency(&ps->qpc_freq);
    QueryPerformanceCounter(&ps->qpc_start);

    /* Unique-ish class name */
    lstrcpyA(ps->class_name, "HostAile_Win32_Window");

    memset(&wc, 0, sizeof(wc));
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc   = hostaile_win32_wndproc;
    wc.hInstance     = ps->hinst;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = ps->class_name;

    ps->class_atom = RegisterClassExA(&wc);
    if (!ps->class_atom) {
        free(ps);
        return HOSTA_ERROR_INIT;
    }

    *out_platform_state = ps;
    return HOSTA_OK;
}

static void win32_shutdown(void* platform_state)
{
    Win32_PlatformState* ps = (Win32_PlatformState*)platform_state;
    if (!ps) return;

    if (ps->class_atom) {
        UnregisterClassA(ps->class_name, ps->hinst);
        ps->class_atom = 0;
    }

    free(ps);
}

static Host_Result win32_window_create(void* platform_state,
                                      const Host_WindowDesc* desc,
                                      void** out_window_state)
{
    Win32_PlatformState* ps;
    Win32_WindowState* ws;
    DWORD style, ex_style;
    RECT rc;
    int w, h;
    const char* title;
    HWND hwnd;

    if (!platform_state || !desc || !out_window_state) return HOSTA_ERROR_ARGUMENT;
    ps = (Win32_PlatformState*)platform_state;

    ws = (Win32_WindowState*)malloc(sizeof(Win32_WindowState));
    if (!ws) return HOSTA_ERROR_OUT_OF_MEM;
    memset(ws, 0, sizeof(Win32_WindowState));

    ws->ps = ps;

    title = desc->title ? desc->title : "HostAile";

    style = WS_OVERLAPPEDWINDOW;
    ex_style = 0;

    if (!desc->resizable) {
        style &= ~(WS_THICKFRAME | WS_MAXIMIZEBOX);
    }

    /* Compute window rect for requested client size */
    w = (desc->width  > 0) ? desc->width  : 640;
    h = (desc->height > 0) ? desc->height : 480;

    rc.left = 0; rc.top = 0; rc.right = w; rc.bottom = h;
    AdjustWindowRectEx(&rc, style, FALSE, ex_style);

    hwnd = CreateWindowExA(
        ex_style,
        ps->class_name,
        title,
        style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        (int)(rc.right - rc.left),
        (int)(rc.bottom - rc.top),
        NULL,
        NULL,
        ps->hinst,
        NULL
    );

    if (!hwnd) {
        free(ws);
        return HOSTA_ERROR_BACKEND;
    }

    ws->hwnd = hwnd;
    ws->should_close = 0;

#if defined(_WIN64)
    SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)ws);
#else
    SetWindowLong(hwnd, GWL_USERDATA, (LONG)ws);
#endif

    ps->window_count += 1;

    if (desc->visible) {
        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);
    }

    win32_update_client_size(ws);

    *out_window_state = ws;
    return HOSTA_OK;
}

static void win32_window_destroy(void* platform_state, void* window_state)
{
    Win32_WindowState* ws = (Win32_WindowState*)window_state;
    (void)platform_state;

    if (!ws) return;

    if (ws->hwnd) {
        /* DestroyWindow will trigger WM_DESTROY which decrements window_count. */
        DestroyWindow(ws->hwnd);
        ws->hwnd = NULL;
    }

    free(ws);
}

static Host_Result win32_window_set_title(void* platform_state, void* window_state, const char* title)
{
    Win32_WindowState* ws = (Win32_WindowState*)window_state;
    (void)platform_state;

    if (!ws || !ws->hwnd || !title) return HOSTA_ERROR_ARGUMENT;
    SetWindowTextA(ws->hwnd, title);
    return HOSTA_OK;
}

static void win32_window_get_client_size(void* platform_state, void* window_state, int* out_w, int* out_h)
{
    Win32_WindowState* ws = (Win32_WindowState*)window_state;
    (void)platform_state;
    if (!ws || !out_w || !out_h) return;

    win32_update_client_size(ws);

    *out_w = ws->client_w;
    *out_h = ws->client_h;
}

static int win32_window_should_close(void* platform_state, void* window_state)
{
    Win32_WindowState* ws = (Win32_WindowState*)window_state;
    (void)platform_state;
    if (!ws) return 1;
    return ws->should_close ? 1 : 0;
}

static Host_Result win32_window_query(void* platform_state, void* window_state, HostA_U32 iid, Host_NativeHandle* out)
{
    Win32_PlatformState* ps = (Win32_PlatformState*)platform_state;
    Win32_WindowState* ws = (Win32_WindowState*)window_state;

    if (!out) return HOSTA_ERROR_ARGUMENT;
    out->ptr = 0;
    out->uptr = 0;

    if (!ps || !ws) return HOSTA_ERROR_ARGUMENT;

    if (iid == HOSTA_IID_NATIVE_WINDOW || iid == HOSTA_IID_WIN32_HWND) {
        out->ptr = (void*)ws->hwnd;
        out->uptr = (HostA_UPTR)ws->hwnd;
        return HOSTA_OK;
    }

    if (iid == HOSTA_IID_WIN32_HINSTANCE) {
        out->ptr = (void*)ps->hinst;
        out->uptr = (HostA_UPTR)ps->hinst;
        return HOSTA_OK;
    }

    return HOSTA_ERROR_UNSUPPORTED;
}

static Host_Result win32_query(void* platform_state, HostA_U32 iid, Host_NativeHandle* out)
{
    Win32_PlatformState* ps = (Win32_PlatformState*)platform_state;

    if (!out) return HOSTA_ERROR_ARGUMENT;
    out->ptr = 0;
    out->uptr = 0;

    if (!ps) return HOSTA_ERROR_ARGUMENT;

    if (iid == HOSTA_IID_WIN32_HINSTANCE) {
        out->ptr = (void*)ps->hinst;
        out->uptr = (HostA_UPTR)ps->hinst;
        return HOSTA_OK;
    }

    return HOSTA_ERROR_UNSUPPORTED;
}

static int win32_poll_events(void* platform_state)
{
    Win32_PlatformState* ps = (Win32_PlatformState*)platform_state;
    MSG msg;

    if (!ps) return 1;

    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            ps->quit_requested = 1;
        }
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return ps->quit_requested ? 1 : 0;
}

static double win32_time_seconds(void* platform_state)
{
    Win32_PlatformState* ps = (Win32_PlatformState*)platform_state;
    LARGE_INTEGER now;
    double t;

    if (!ps) return 0.0;

    QueryPerformanceCounter(&now);
    t = (double)(now.QuadPart - ps->qpc_start.QuadPart) / (double)ps->qpc_freq.QuadPart;
    return t;
}

static void win32_sleep_milliseconds(void* platform_state, int ms)
{
    (void)platform_state;
    Sleep((DWORD)ms);
}

static const Host_PlatformVTable g_win32_vt = {
    "win32",
    win32_init,
    win32_shutdown,
    win32_window_create,
    win32_window_destroy,
    win32_window_set_title,
    win32_window_get_client_size,
    win32_window_should_close,
    win32_window_query,
    win32_query,
    win32_poll_events,
    win32_time_seconds,
    win32_sleep_milliseconds
};

void hostaile_register_platform_win32(void)
{
    host_register_platform_backend(&g_win32_vt);
}

#else
/* Non-Windows build: provide a stub symbol so builtin registration can link. */
#include "hostaile/hostaile_backend.h"
void hostaile_register_platform_win32(void) { }
#endif
