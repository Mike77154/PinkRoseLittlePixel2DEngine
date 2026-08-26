#ifndef PR_PRESENTER_H
#define PR_PRESENTER_H

#include "pr_commands.h"

PR_EXTERN_C_BEGIN

typedef enum PR_Result {
    PR_OK = 0,
    PR_ERR_INVALID_ARG = -1,
    PR_ERR_UNSUPPORTED = -2,
    PR_ERR_OOM = -3,
    PR_ERR_PLATFORM = -4,
    PR_ERR_STATE = -5,
    PR_ERR_DEVICE_LOST = -6,
    PR_ERR_NOT_READY = -7,
    PR_ERR_PRESENT_FAILED = -8
} PR_Result;

typedef enum PR_Platform {
    PR_PLATFORM_NONE    = 0,
    PR_PLATFORM_MEMORY  = 1,
    PR_PLATFORM_WIN32   = 2,
    PR_PLATFORM_X11     = 3,
    PR_PLATFORM_WAYLAND = 4,
    PR_PLATFORM_COCOA   = 5,
    PR_PLATFORM_ANDROID = 6
} PR_Platform;

typedef enum PR_BackendKind {
    PR_BACKEND_NULL        = 0,
    PR_BACKEND_MEMORY      = 1,
    PR_BACKEND_WIN32_GDI   = 2,
    PR_BACKEND_WIN32_GL    = 3,
    PR_BACKEND_WIN32_DX9   = 4,
    PR_BACKEND_WIN32_D3D11 = 5,
    PR_BACKEND_VULKAN      = 6
} PR_BackendKind;

typedef enum PR_PresentFlags {
    PR_PRESENT_DEFAULT      = 0,
    PR_PRESENT_KEEP_STAGE   = 1,
    PR_PRESENT_COMPOSE_ONLY = 2
} PR_PresentFlags;

typedef struct PR_BackendCaps {
    int cpu_present;
    int native_window;
    int gpu_texture_upload;
    int vsync_control;
    int multi_instance;
    int fixed_function_only;
    int shader_postfx_ready;
    int dirty_rect_present;
} PR_BackendCaps;

typedef struct PR_BackendInfo {
    PR_BackendCaps caps;
    int compiled;
    int available;
    int surface_supported;
    int experimental;
    int requires_compat_profile;
    int requires_device_reset;
} PR_BackendInfo;

typedef struct PR_MemorySurfaceDesc {
    void *pixels;
    int width;
    int height;
    int stride_bytes;
    PR_PixelFormat format;
} PR_MemorySurfaceDesc;

typedef struct PR_Win32SurfaceDesc {
    void *hwnd;
    void *hinstance;
} PR_Win32SurfaceDesc;

typedef struct PR_X11SurfaceDesc {
    void *display;
    unsigned long window;
    int screen;
} PR_X11SurfaceDesc;

typedef struct PR_WaylandSurfaceDesc {
    void *display;
    void *surface;
} PR_WaylandSurfaceDesc;

typedef struct PR_CocoaSurfaceDesc {
    void *ns_view;
    void *ns_window;
} PR_CocoaSurfaceDesc;

typedef struct PR_AndroidSurfaceDesc {
    void *native_window;
} PR_AndroidSurfaceDesc;

typedef union PR_SurfaceHandle {
    PR_MemorySurfaceDesc memory;
    PR_Win32SurfaceDesc win32;
    PR_X11SurfaceDesc x11;
    PR_WaylandSurfaceDesc wayland;
    PR_CocoaSurfaceDesc cocoa;
    PR_AndroidSurfaceDesc android;
} PR_SurfaceHandle;

typedef struct PR_NativeSurface {
    PR_Platform platform;
    PR_SurfaceHandle handle;
} PR_NativeSurface;

typedef struct PR_PresenterDesc {
    PR_BackendKind backend_kind;
    PR_NativeSurface surface;
    int output_width;
    int output_height;
    PR_OutputPolicy policy;
    int tile_width;
    int tile_height;
} PR_PresenterDesc;

typedef struct PR_PostFXDesc {
    int enabled;
    pr_fixed brightness;
    pr_fixed contrast;
    pr_fixed saturation;
    pr_fixed scanline_strength;
    pr_u32 tint_color;
} PR_PostFXDesc;

typedef struct PR_Presenter PR_Presenter;

void pr_postfx_desc_default(PR_PostFXDesc *postfx);

const char *pr_backend_name(PR_BackendKind kind);
const char *pr_result_string(int result);

int pr_backend_is_compiled(PR_BackendKind kind);
int pr_backend_is_supported(PR_BackendKind kind, const PR_NativeSurface *surface);
int pr_backend_probe(PR_BackendKind kind,
                     const PR_NativeSurface *surface,
                     PR_BackendInfo *out_info);

int  pr_presenter_create(PR_Presenter **out_presenter, const PR_PresenterDesc *desc);
void pr_presenter_destroy(PR_Presenter *presenter);
int  pr_presenter_resize(PR_Presenter *presenter, int output_width, int output_height);
int  pr_presenter_set_policy(PR_Presenter *presenter, const PR_OutputPolicy *policy);
void pr_presenter_get_policy(PR_Presenter *presenter, PR_OutputPolicy *out_policy);
void pr_presenter_get_caps(PR_Presenter *presenter, PR_BackendCaps *out_caps);
int  pr_presenter_set_postfx(PR_Presenter *presenter, const PR_PostFXDesc *postfx);
void pr_presenter_get_postfx(PR_Presenter *presenter, PR_PostFXDesc *out_postfx);
void pr_presenter_get_dirty_rect(PR_Presenter *presenter,
                                 PR_RectI *out_rect,
                                 int *out_valid);
int  pr_presenter_get_dirty_rect_count(PR_Presenter *presenter);
int  pr_presenter_get_dirty_rect_at(PR_Presenter *presenter,
                                    int index,
                                    PR_RectI *out_rect);
void pr_presenter_get_stage_frame(PR_Presenter *presenter,
                                  PR_FrameDesc *out_stage_frame);
int  pr_presenter_set_tile_size(PR_Presenter *presenter,
                                 int tile_width,
                                 int tile_height);
void pr_presenter_get_tile_size(PR_Presenter *presenter,
                                int *out_tile_width,
                                int *out_tile_height);
int  pr_presenter_get_dirty_tile_count(PR_Presenter *presenter);
int  pr_presenter_get_dirty_tile_rect_at(PR_Presenter *presenter,
                                         int index,
                                         PR_RectI *out_rect);
int  pr_presenter_present(PR_Presenter *presenter,
                          const PR_FrameDesc *source,
                          const PR_CommandList *commands);
int  pr_presenter_present_ex(PR_Presenter *presenter,
                             const PR_FrameDesc *source,
                             const PR_CommandList *commands,
                             unsigned int flags);

PR_EXTERN_C_END

#endif
