#include "presenter_d3d11.h"
#include "include/presentators/presentators.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

struct PresenterD3D11 {
    PR_Presenter *presenter;
    HWND hwnd;
    struct PresenterD3D11 *next_legacy;
};

static PresenterD3D11 *g_presenters = (PresenterD3D11 *)0;

static int pr_make_presenter_desc(PR_PresenterDesc *out_desc, HWND hwnd, int cw, int ch)
{
    PR_OutputPolicy policy;

    if (!out_desc || !hwnd || cw <= 0 || ch <= 0) {
        return PR_ERR_INVALID_ARG;
    }

    pr_output_policy_default(&policy);
    memset(out_desc, 0, sizeof(*out_desc));
    out_desc->backend_kind = PR_BACKEND_WIN32_D3D11;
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

static PresenterD3D11 *pr_find_legacy_presenter(HWND hwnd)
{
    PresenterD3D11 *node;

    node = g_presenters;
    while (node) {
        if (node->hwnd == hwnd) {
            return node;
        }
        node = node->next_legacy;
    }

    return (PresenterD3D11 *)0;
}

int presenter_d3d11_create(PresenterD3D11 **out_presenter, HWND hwnd, int cw, int ch)
{
    PresenterD3D11 *instance;
    PR_PresenterDesc desc;
    int rc;

    if (!out_presenter) {
        return PR_ERR_INVALID_ARG;
    }

    *out_presenter = (PresenterD3D11 *)0;
    rc = pr_make_presenter_desc(&desc, hwnd, cw, ch);
    if (rc != PR_OK) {
        return rc;
    }

    instance = (PresenterD3D11 *)calloc(1u, sizeof(PresenterD3D11));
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

void presenter_d3d11_destroy(PresenterD3D11 *presenter)
{
    if (!presenter) {
        return;
    }

    if (presenter->presenter) {
        pr_presenter_destroy(presenter->presenter);
    }

    free(presenter);
}

int presenter_d3d11_resize(PresenterD3D11 *presenter, int cw, int ch)
{
    if (!presenter || !presenter->presenter) {
        return PR_ERR_INVALID_ARG;
    }

    return pr_presenter_resize(presenter->presenter, cw, ch);
}

int presenter_d3d11_set_policy(PresenterD3D11 *presenter, const PR_OutputPolicy *policy)
{
    if (!presenter || !presenter->presenter || !policy) {
        return PR_ERR_INVALID_ARG;
    }

    return pr_presenter_set_policy(presenter->presenter, policy);
}

int presenter_d3d11_set_postfx(PresenterD3D11 *presenter, const PR_PostFXDesc *postfx)
{
    if (!presenter || !presenter->presenter || !postfx) {
        return PR_ERR_INVALID_ARG;
    }

    return pr_presenter_set_postfx(presenter->presenter, postfx);
}

int presenter_d3d11_present_frame(PresenterD3D11 *presenter,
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

    rc = pr_presenter_resize(presenter->presenter, cw, ch);
    if (rc != PR_OK) {
        return rc;
    }

    return pr_presenter_present(presenter->presenter, &frame, (const PR_CommandList *)0);
}

int presenter_d3d11_init(HWND hwnd)
{
    PresenterD3D11 *instance;
    int rc;

    if (pr_find_legacy_presenter(hwnd)) {
        return PR_OK;
    }

    instance = (PresenterD3D11 *)0;
    rc = presenter_d3d11_create(&instance, hwnd, 1, 1);
    if (rc != PR_OK) {
        return rc;
    }

    instance->next_legacy = g_presenters;
    g_presenters = instance;
    return PR_OK;
}

void presenter_d3d11_shutdown(void)
{
    PresenterD3D11 *node;

    node = g_presenters;
    while (node) {
        PresenterD3D11 *next;

        next = node->next_legacy;
        presenter_d3d11_destroy(node);
        node = next;
    }

    g_presenters = (PresenterD3D11 *)0;
}

int presenter_d3d11_present(HWND hwnd,
                            const GFX_Color *fb,
                            int w,
                            int h,
                            int cw,
                            int ch)
{
    PresenterD3D11 *instance;

    instance = pr_find_legacy_presenter(hwnd);
    if (!instance) {
        int rc;

        rc = presenter_d3d11_init(hwnd);
        if (rc != PR_OK) {
            return rc;
        }
        instance = pr_find_legacy_presenter(hwnd);
    }
    if (!instance) {
        return PR_ERR_STATE;
    }

    return presenter_d3d11_present_frame(instance, fb, w, h, cw, ch);
}
