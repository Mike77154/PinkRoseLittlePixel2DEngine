#include "presenter_dx9.h"
#include "include/presentators/presentators.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

struct PresenterDX9 {
    PR_Presenter *presenter;
    HWND hwnd;
    struct PresenterDX9 *next_legacy;
};

static PresenterDX9 *g_presenters = (PresenterDX9 *)0;

static int pr_make_presenter_desc(PR_PresenterDesc *out_desc, HWND hwnd, int cw, int ch)
{
    PR_OutputPolicy policy;

    if (!out_desc || !hwnd || cw <= 0 || ch <= 0) {
        return PR_ERR_INVALID_ARG;
    }

    pr_output_policy_default(&policy);
    memset(out_desc, 0, sizeof(*out_desc));
    out_desc->backend_kind = PR_BACKEND_WIN32_DX9;
    out_desc->surface.platform = PR_PLATFORM_WIN32;
    out_desc->surface.handle.win32.hwnd = hwnd;
    out_desc->output_width = cw;
    out_desc->output_height = ch;
    out_desc->policy = policy;
    return PR_OK;
}

static int pr_build_frame(PR_FrameDesc *out_frame,
                          const GFX_Color *fb,
                          int w,
                          int h)
{
    if (!out_frame || !fb || w <= 0 || h <= 0) {
        return PR_ERR_INVALID_ARG;
    }
    if (w > (INT_MAX / 4)) {
        return PR_ERR_INVALID_ARG;
    }

    out_frame->pixels = fb;
    out_frame->width = w;
    out_frame->height = h;
    out_frame->stride_bytes = w * 4;
    out_frame->format = PR_PIXEL_XRGB8888;
    return PR_OK;
}

static PresenterDX9 *pr_find_legacy_presenter(HWND hwnd)
{
    PresenterDX9 *node;

    node = g_presenters;
    while (node) {
        if (node->hwnd == hwnd) {
            return node;
        }
        node = node->next_legacy;
    }

    return (PresenterDX9 *)0;
}

int presenter_dx9_create(PresenterDX9 **out_presenter, HWND hwnd, int cw, int ch)
{
    PresenterDX9 *instance;
    PR_PresenterDesc desc;
    int rc;

    if (!out_presenter) {
        return PR_ERR_INVALID_ARG;
    }

    *out_presenter = (PresenterDX9 *)0;
    rc = pr_make_presenter_desc(&desc, hwnd, cw, ch);
    if (rc != PR_OK) {
        return rc;
    }

    instance = (PresenterDX9 *)calloc(1u, sizeof(PresenterDX9));
    if (!instance) {
        return PR_ERR_OOM;
    }

    rc = pr_presenter_create(&instance->presenter, &desc);
    if (rc != PR_OK) {
        free(instance);
        return rc;
    }

    instance->hwnd = hwnd;
    *out_presenter = instance;
    return PR_OK;
}

void presenter_dx9_destroy(PresenterDX9 *presenter)
{
    if (!presenter) {
        return;
    }

    if (presenter->presenter) {
        pr_presenter_destroy(presenter->presenter);
    }

    free(presenter);
}

int presenter_dx9_resize(PresenterDX9 *presenter, int cw, int ch)
{
    if (!presenter || !presenter->presenter) {
        return PR_ERR_INVALID_ARG;
    }

    return pr_presenter_resize(presenter->presenter, cw, ch);
}

int presenter_dx9_present_frame(PresenterDX9 *presenter,
                         const GFX_Color *fb,
                         int w,
                         int h,
                         int cw,
                         int ch)
{
    PR_FrameDesc frame;
    int rc;

    if (!presenter || !presenter->presenter) {
        return PR_ERR_INVALID_ARG;
    }

    rc = pr_build_frame(&frame, fb, w, h);
    if (rc != PR_OK) {
        return rc;
    }

    rc = presenter_dx9_resize(presenter, cw, ch);
    if (rc != PR_OK) {
        return rc;
    }

    return pr_presenter_present(presenter->presenter, &frame, (const PR_CommandList *)0);
}

static int pr_ensure_legacy_presenter(PresenterDX9 **out_presenter, HWND hwnd, int cw, int ch)
{
    PresenterDX9 *instance;
    int rc;

    if (!out_presenter) {
        return PR_ERR_INVALID_ARG;
    }

    *out_presenter = (PresenterDX9 *)0;
    instance = pr_find_legacy_presenter(hwnd);
    if (instance) {
        *out_presenter = instance;
        return PR_OK;
    }

    rc = presenter_dx9_create(&instance, hwnd, cw, ch);
    if (rc != PR_OK) {
        return rc;
    }

    instance->next_legacy = g_presenters;
    g_presenters = instance;
    *out_presenter = instance;
    return PR_OK;
}

int presenter_dx9_init(HWND hwnd)
{
    PresenterDX9 *instance;

    return pr_ensure_legacy_presenter(&instance, hwnd, 640, 480);
}

void presenter_dx9_shutdown(void)
{
    PresenterDX9 *node;
    PresenterDX9 *next;

    node = g_presenters;
    g_presenters = (PresenterDX9 *)0;
    while (node) {
        next = node->next_legacy;
        presenter_dx9_destroy(node);
        node = next;
    }
}

int presenter_dx9_present(HWND hwnd,
                   const GFX_Color *fb,
                   int w,
                   int h,
                   int cw,
                   int ch)
{
    PresenterDX9 *instance;
    int rc;

    if (!hwnd) {
        return PR_ERR_INVALID_ARG;
    }

    rc = pr_ensure_legacy_presenter(&instance, hwnd, cw, ch);
    if (rc != PR_OK) {
        return rc;
    }

    return presenter_dx9_present_frame(instance, fb, w, h, cw, ch);
}
