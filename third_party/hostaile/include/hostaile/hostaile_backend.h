/* hostaile_backend.h - Backend authoring API for HostAile
 *
 * This header is intended for writing custom backends that can be registered at runtime.
 * It is still platform-agnostic (does NOT include windows.h/X11/etc).
 */

#ifndef HOSTAILE_BACKEND_H
#define HOSTAILE_BACKEND_H

#include "hostaile.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Forward (opaque to backend headers, but passed as a pointer). */
struct Host_Window;

/* ------------------------------------------------------------------------- */
/* Platform backend vtable                                                    */
/* ------------------------------------------------------------------------- */

typedef struct Host_PlatformVTable {
    const char* name;

    /* Global init/shutdown for the platform backend. */
    Host_Result (*init)(void** out_platform_state);
    void        (*shutdown)(void* platform_state);

    /* Create/destroy a window. */
    Host_Result (*window_create)(void* platform_state,
                                 const Host_WindowDesc* desc,
                                 void** out_window_state);

    void        (*window_destroy)(void* platform_state, void* window_state);

    /* Optional: set title (return HOSTA_ERROR_UNSUPPORTED if not supported). */
    Host_Result (*window_set_title)(void* platform_state, void* window_state, const char* title);

    /* Client area size in pixels. */
    void        (*window_get_client_size)(void* platform_state, void* window_state,
                                          int* out_w, int* out_h);

    /* Return non-zero if the window should close (e.g. user clicked the close button). */
    int         (*window_should_close)(void* platform_state, void* window_state);

    /* Query native handles.
     * - HOSTA_IID_NATIVE_WINDOW should always be supported.
     * - HOSTA_IID_NATIVE_DISPLAY optional (X11/Wayland).
     */
    Host_Result (*window_query)(void* platform_state, void* window_state,
                                HostA_U32 iid, Host_NativeHandle* out);

    /* Global platform query (connection objects, etc.). */
    Host_Result (*query)(void* platform_state, HostA_U32 iid, Host_NativeHandle* out);

    /* Pump events. Return non-zero if app should quit. */
    int         (*poll_events)(void* platform_state);

    /* Time in seconds. */
    double      (*time_seconds)(void* platform_state);

    /* Sleep helper. */
    void        (*sleep_milliseconds)(void* platform_state, int ms);
} Host_PlatformVTable;

/* ------------------------------------------------------------------------- */
/* Gfx backend vtable                                                         */
/* ------------------------------------------------------------------------- */

typedef struct Host_GfxVTable {
    const char* name;

    Host_Result (*create)(Host_Window* owner_window,
                          const Host_GfxDesc* desc,
                          void** out_gfx_state);

    void        (*destroy)(void* gfx_state);

    Host_Result (*resize)(void* gfx_state, int w, int h);

    Host_Result (*make_current)(void* gfx_state);

    Host_Result (*present)(void* gfx_state);

    Host_Result (*lock_pixels)(void* gfx_state, Host_PixelBuffer* out);
    void        (*unlock_pixels)(void* gfx_state);

    Host_Result (*query)(void* gfx_state, HostA_U32 iid, Host_NativeHandle* out);
} Host_GfxVTable;

/* ------------------------------------------------------------------------- */
/* Registration API                                                           */
/* ------------------------------------------------------------------------- */

Host_Result host_register_platform_backend(const Host_PlatformVTable* vt);
Host_Result host_register_gfx_backend(const Host_GfxVTable* vt);

/* Helpers to find a backend by name. Returns NULL if not found. */
const Host_PlatformVTable* host_find_platform_backend(const char* name);
const Host_GfxVTable*      host_find_gfx_backend(const char* name);

#ifdef __cplusplus
}
#endif

#endif /* HOSTAILE_BACKEND_H */
