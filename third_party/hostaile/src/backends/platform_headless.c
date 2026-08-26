/* platform_headless.c - portable headless platform backend */

#include <stdlib.h>
#include <string.h>

#include "hostaile/hostaile_backend.h"

#if defined(_WIN32)
  #include <windows.h>
#else
  #include <sys/time.h>
  #include <unistd.h>
#endif

typedef struct Headless_PlatformState {
    double t0;
} Headless_PlatformState;

typedef struct Headless_WindowState {
    int w;
    int h;
    Host_Window* owner;
} Headless_WindowState;

static double headless_now_seconds(void)
{
#if defined(_WIN32)
    static LARGE_INTEGER freq;
    LARGE_INTEGER c;
    if (freq.QuadPart == 0) {
        QueryPerformanceFrequency(&freq);
    }
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)freq.QuadPart;
#else
    struct timeval tv;
    gettimeofday(&tv, 0);
    return (double)tv.tv_sec + (double)tv.tv_usec / 1000000.0;
#endif
}

static Host_Result headless_init(void** out_state)
{
    Headless_PlatformState* st;

    if (!out_state) return HOSTA_ERROR_ARGUMENT;

    st = (Headless_PlatformState*)malloc(sizeof(Headless_PlatformState));
    if (!st) return HOSTA_ERROR_OUT_OF_MEM;

    st->t0 = headless_now_seconds();

    *out_state = st;
    return HOSTA_OK;
}

static void headless_shutdown(void* state)
{
    if (state) free(state);
}

static Host_Result headless_window_create(void* platform_state,
                                         const Host_WindowDesc* desc,
                                         void** out_window_state)
{
    Headless_WindowState* ws;

    (void)platform_state;

    if (!desc || !out_window_state) return HOSTA_ERROR_ARGUMENT;

    ws = (Headless_WindowState*)malloc(sizeof(Headless_WindowState));
    if (!ws) return HOSTA_ERROR_OUT_OF_MEM;

    ws->w = desc->width;
    ws->h = desc->height;
    ws->owner = 0;

    *out_window_state = ws;
    return HOSTA_OK;
}

static void headless_window_destroy(void* platform_state, void* window_state)
{
    (void)platform_state;
    if (window_state) free(window_state);
}

static Host_Result headless_window_set_title(void* platform_state, void* window_state, const char* title)
{
    (void)platform_state;
    (void)window_state;
    (void)title;
    return HOSTA_ERROR_UNSUPPORTED;
}

static void headless_window_get_client_size(void* platform_state, void* window_state,
                                            int* out_w, int* out_h)
{
    Headless_WindowState* ws;
    (void)platform_state;

    if (!window_state || !out_w || !out_h) return;
    ws = (Headless_WindowState*)window_state;

    *out_w = ws->w;
    *out_h = ws->h;
}

static int headless_window_should_close(void* platform_state, void* window_state)
{
    (void)platform_state;
    (void)window_state;
    return 0;
}

static Host_Result headless_window_query(void* platform_state, void* window_state,
                                         HostA_U32 iid, Host_NativeHandle* out)
{
    (void)platform_state;
    (void)window_state;

    if (!out) return HOSTA_ERROR_ARGUMENT;
    out->ptr = 0;
    out->uptr = 0;

    if (iid == HOSTA_IID_NATIVE_WINDOW) {
        return HOSTA_OK;
    }
    if (iid == HOSTA_IID_NATIVE_DISPLAY) {
        return HOSTA_OK;
    }
    return HOSTA_ERROR_UNSUPPORTED;
}

static Host_Result headless_query(void* platform_state, HostA_U32 iid, Host_NativeHandle* out)
{
    (void)platform_state;
    (void)iid;
    if (!out) return HOSTA_ERROR_ARGUMENT;
    out->ptr = 0;
    out->uptr = 0;
    return HOSTA_ERROR_UNSUPPORTED;
}

static int headless_poll_events(void* platform_state)
{
    (void)platform_state;
    return 0;
}

static double headless_time_seconds(void* platform_state)
{
    Headless_PlatformState* st;

    if (!platform_state) return 0.0;
    st = (Headless_PlatformState*)platform_state;
    return headless_now_seconds() - st->t0;
}

static void headless_sleep_milliseconds(void* platform_state, int ms)
{
    (void)platform_state;
#if defined(_WIN32)
    Sleep((DWORD)ms);
#else
    if (ms <= 0) return;
    usleep((unsigned int)ms * 1000u);
#endif
}

static const Host_PlatformVTable g_headless_vt = {
    "headless",
    headless_init,
    headless_shutdown,
    headless_window_create,
    headless_window_destroy,
    headless_window_set_title,
    headless_window_get_client_size,
    headless_window_should_close,
    headless_window_query,
    headless_query,
    headless_poll_events,
    headless_time_seconds,
    headless_sleep_milliseconds
};

void hostaile_register_platform_headless(void)
{
    host_register_platform_backend(&g_headless_vt);
}
