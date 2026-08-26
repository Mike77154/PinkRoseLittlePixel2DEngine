#include "../pr_internal.h"

#if defined(_WIN32)

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static int pr_gdi_create(PR_Presenter *presenter)
{
    if (!presenter) {
        return PR_ERR_INVALID_ARG;
    }
    if (presenter->surface.platform != PR_PLATFORM_WIN32 ||
        !presenter->surface.handle.win32.hwnd) {
        return PR_ERR_PLATFORM;
    }

    presenter->caps.cpu_present = 1;
    presenter->caps.native_window = 1;
    presenter->caps.gpu_texture_upload = 0;
    presenter->caps.vsync_control = 0;
    presenter->caps.multi_instance = 1;
    presenter->caps.fixed_function_only = 1;
    presenter->caps.shader_postfx_ready = 0;
    return PR_OK;
}

static void pr_gdi_destroy(PR_Presenter *presenter)
{
    (void)presenter;
}

static int pr_gdi_resize(PR_Presenter *presenter, int width, int height)
{
    (void)presenter;
    (void)width;
    (void)height;
    return PR_OK;
}

static int pr_gdi_present(PR_Presenter *presenter, const PR_TargetDesc *stage)
{
    HWND hwnd;
    HDC hdc;
    BITMAPINFO bmi;
    int copied_lines;

    if (!presenter || !stage) {
        return PR_ERR_INVALID_ARG;
    }

    hwnd = (HWND)presenter->surface.handle.win32.hwnd;
    if (!hwnd) {
        return PR_ERR_PLATFORM;
    }

    hdc = GetDC(hwnd);
    if (!hdc) {
        return PR_ERR_STATE;
    }

    ZeroMemory(&bmi, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = stage->width;
    bmi.bmiHeader.biHeight = -stage->height;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    copied_lines = StretchDIBits(hdc,
                                 0,
                                 0,
                                 stage->width,
                                 stage->height,
                                 0,
                                 0,
                                 stage->width,
                                 stage->height,
                                 stage->pixels,
                                 &bmi,
                                 DIB_RGB_COLORS,
                                 SRCCOPY);

    ReleaseDC(hwnd, hdc);
    if (copied_lines == GDI_ERROR) {
        return PR_ERR_PRESENT_FAILED;
    }

    return PR_OK;
}

#else

static int pr_gdi_create(PR_Presenter *presenter)
{
    (void)presenter;
    return PR_ERR_UNSUPPORTED;
}

static void pr_gdi_destroy(PR_Presenter *presenter)
{
    (void)presenter;
}

static int pr_gdi_resize(PR_Presenter *presenter, int width, int height)
{
    (void)presenter;
    (void)width;
    (void)height;
    return PR_ERR_UNSUPPORTED;
}

static int pr_gdi_present(PR_Presenter *presenter, const PR_TargetDesc *stage)
{
    (void)presenter;
    (void)stage;
    return PR_ERR_UNSUPPORTED;
}

#endif

const PR_BackendOps *pr_backend_ops_win32_gdi(void)
{
    static const PR_BackendOps ops = {
        "win32-gdi",
        pr_gdi_create,
        pr_gdi_destroy,
        pr_gdi_resize,
        pr_gdi_present,
        (int (*)(PR_Presenter *, const PR_TargetDesc *, const PR_RectI *))0,
        (int (*)(PR_Presenter *, const PR_TargetDesc *, const PR_RectI *, int))0
    };

    return &ops;
}
