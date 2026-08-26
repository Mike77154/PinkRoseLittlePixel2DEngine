/* hostaile.h - HostAile "host" library (window + events + time + optional gfx context)
 *
 * Goals:
 *  - No dependency on other user libraries (only OS/system SDKs when a backend is enabled).
 *  - Pluggable backends (platform + gfx) so other libraries can be "plugged in" lego-style.
 *  - C89-friendly public API (no platform headers required).
 *
 * Notes:
 *  - This header is platform-agnostic. Native handles are obtained via host_*_query().
 */

#ifndef HOSTAILE_H
#define HOSTAILE_H

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------------------- */
/* Basic portable integer types (C89-friendly)                                */
/* ------------------------------------------------------------------------- */

#if defined(_MSC_VER)
  typedef unsigned __int32 HostA_U32;
  #if defined(_WIN64)
    typedef unsigned __int64 HostA_UPTR;
  #else
    typedef unsigned __int32 HostA_UPTR;
  #endif
#else
  /* Prefer stdint.h when available. Most compilers provide it even in C89 mode. */
  #include <stdint.h>
  typedef uint32_t HostA_U32;
  typedef uintptr_t HostA_UPTR;
#endif

/* ------------------------------------------------------------------------- */
/* Opaque types                                                               */
/* ------------------------------------------------------------------------- */

typedef struct Host_Window Host_Window;
typedef struct Host_Gfx    Host_Gfx;

/* ------------------------------------------------------------------------- */
/* Result codes                                                               */
/* ------------------------------------------------------------------------- */

typedef enum Host_Result {
    HOSTA_OK = 0,

    HOSTA_ERROR_INIT       = -1,
    HOSTA_ERROR_BACKEND    = -2,
    HOSTA_ERROR_ARGUMENT   = -3,
    HOSTA_ERROR_OUT_OF_MEM = -4,
    HOSTA_ERROR_UNSUPPORTED= -5,
    HOSTA_ERROR_NOT_READY  = -6
} Host_Result;

/* ------------------------------------------------------------------------- */
/* FourCC + interface IDs                                                     */
/* ------------------------------------------------------------------------- */

#define HOSTA_FOURCC(a,b,c,d) \
    ((HostA_U32)( ((HostA_U32)(a)      ) | ((HostA_U32)(b) << 8) | \
                  ((HostA_U32)(c) << 16) | ((HostA_U32)(d) << 24) ))

/* Universal query IDs */
#define HOSTA_IID_NATIVE_WINDOW   HOSTA_FOURCC('N','W','I','N') /* "native window" */
#define HOSTA_IID_NATIVE_DISPLAY  HOSTA_FOURCC('N','D','S','P') /* display/connection (X11/Wayland) */

/* Win32 specific query IDs */
#define HOSTA_IID_WIN32_HWND      HOSTA_FOURCC('H','W','N','D')
#define HOSTA_IID_WIN32_HINSTANCE HOSTA_FOURCC('H','I','N','S')
#define HOSTA_IID_WIN32_HDC       HOSTA_FOURCC('H','D','C',' ')
#define HOSTA_IID_WIN32_HGLRC     HOSTA_FOURCC('H','G','L','R')

/* D3D9 specific query IDs */
#define HOSTA_IID_D3D9_DEVICE     HOSTA_FOURCC('D','9','D','V')
#define HOSTA_IID_D3D9_OBJECT     HOSTA_FOURCC('D','9','O','B')

/* X11 specific query IDs */
#define HOSTA_IID_X11_DISPLAY     HOSTA_FOURCC('X','D','S','P') /* Display* */
#define HOSTA_IID_X11_WINDOW      HOSTA_FOURCC('X','W','I','N') /* Window */

/* ------------------------------------------------------------------------- */
/* Generic native handle container                                             */
/* ------------------------------------------------------------------------- */

typedef struct Host_NativeHandle {
    void*      ptr;  /* valid for pointer-like handles (HWND, Display*, etc.) */
    HostA_UPTR uptr; /* valid for integer handles (X11 Window, etc.) */
} Host_NativeHandle;

/* ------------------------------------------------------------------------- */
/* Init                                                                       */
/* ------------------------------------------------------------------------- */

typedef struct Host_InitDesc {
    /* Platform backend name.
     *  - NULL or "auto" selects a default for the build/OS.
     *  - Example: "win32", "x11", "wayland", "cocoa", "headless".
     */
    const char* platform_backend;

    /* If non-zero, registers all compiled-in builtin backends before selecting. */
    int register_builtin_backends;
} Host_InitDesc;

/* Initialize HostAile (global). */
Host_Result host_init_ex(const Host_InitDesc* desc);

/* Convenience: equivalent to host_init_ex(NULL). */
Host_Result host_init(void);

/* Shutdown HostAile (global). */
void host_shutdown(void);

/* Get last error message (thread-unsafe simple global buffer). */
const char* host_get_last_error(void);

/* ------------------------------------------------------------------------- */
/* Window                                                                     */
/* ------------------------------------------------------------------------- */

typedef struct Host_WindowDesc {
    const char* title;
    int         width;
    int         height;
    int         fullscreen;  /* legacy field (0/1). Backends may ignore. */
    int         resizable;   /* 0/1 */
    int         visible;     /* 0/1 */
    HostA_U32   flags;       /* HOSTA_WINDOW_* flags (0 for default) */
} Host_WindowDesc;

#define HOSTA_WINDOW_HINT_OPENGL   HOSTA_FOURCC('O','G','L',' ') /* request GL-capable window if needed */
#define HOSTA_WINDOW_HINT_VULKAN   HOSTA_FOURCC('V','K','N',' ') /* request Vulkan-capable window if needed */

/* Create/destroy */
Host_Window* host_window_create(const Host_WindowDesc* desc);
void         host_window_destroy(Host_Window* w);

/* Basic properties */
void host_window_get_client_size(Host_Window* w, int* out_w, int* out_h);
int  host_window_should_close(Host_Window* w);
Host_Result host_window_set_title(Host_Window* w, const char* title);

/* Native handle helpers */
void* host_window_get_native_handle(Host_Window* w); /* legacy convenience */
Host_Result host_window_query(Host_Window* w, HostA_U32 iid, Host_NativeHandle* out);

/* ------------------------------------------------------------------------- */
/* Events / loop                                                              */
/* ------------------------------------------------------------------------- */

/* Pump OS events. Returns non-zero when app should terminate. */
int host_poll_events(void);

/* Sleep helper (best-effort). */
void host_sleep_milliseconds(int ms);

/* Time in seconds (best-effort monotonic). */
double host_time_seconds(void);

/* ------------------------------------------------------------------------- */
/* Graphics context / presentation layer                                      */
/* ------------------------------------------------------------------------- */

typedef struct Host_GfxDesc {
    /* Gfx backend name.
     *  - NULL or \"auto\" selects a default for the current platform.
     *  - Win32 examples: \"win32_d3d9\", \"win32_wgl\", \"win32_gdi\"
     *  - Linux examples: \"x11_glx\", \"x11_egl\", \"x11_sw\"
     *  - macOS examples: \"cocoa_metal\", \"cocoa_opengl\"
     */
    const char* backend;

    int       vsync; /* best-effort */
    HostA_U32 flags; /* reserved for backend-specific toggles (0 default) */
} Host_GfxDesc;

/* Pixel buffer (used by software / GDI backends) */
typedef struct Host_PixelBuffer {
    void* pixels; /* BGRA32 by default */
    int   width;
    int   height;
    int   stride_bytes;
    HostA_U32 format_fourcc; /* e.g. 'B','G','R','A' */
} Host_PixelBuffer;

#define HOSTA_PIXFMT_BGRA32 HOSTA_FOURCC('B','G','R','A')
#define HOSTA_PIXFMT_00RRGGBB HOSTA_FOURCC('R','G','B','0')

/* Create/destroy gfx object bound to a window. */
Host_Gfx*    host_gfx_create(Host_Window* w, const Host_GfxDesc* desc);
void         host_gfx_destroy(Host_Gfx* g);

/* Resize the gfx/swapchain if needed (best-effort). */
Host_Result  host_gfx_resize(Host_Gfx* g, int w, int h);

/* For GL-like backends. No-op for others. */
Host_Result  host_gfx_make_current(Host_Gfx* g);

/* Present / swap. */
Host_Result  host_gfx_present(Host_Gfx* g);

/* Software path: lock/unlock a pixel buffer (if supported). */
Host_Result  host_gfx_lock_pixels(Host_Gfx* g, Host_PixelBuffer* out);
void         host_gfx_unlock_pixels(Host_Gfx* g);

/* Native queries (device pointers, contexts, etc.). */
Host_Result  host_gfx_query(Host_Gfx* g, HostA_U32 iid, Host_NativeHandle* out);

#ifdef __cplusplus
}
#endif

#endif /* HOSTAILE_H */
