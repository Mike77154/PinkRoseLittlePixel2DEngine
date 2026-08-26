#include "vk_presenter.h"
#include "include/presentators/presentators.h"

#include <stdlib.h>
#include <string.h>

struct VkPresenter {
    PR_Presenter *presenter;
};

int vk_presenter_create_sized(VkPresenter **out_presenter,
                              void *native_window,
                              int width,
                              int height)
{
    VkPresenter *vk;
    PR_PresenterDesc desc;
    PR_OutputPolicy policy;
    int rc;

    if (!out_presenter || !native_window || width <= 0 || height <= 0) {
        return PR_ERR_INVALID_ARG;
    }

    *out_presenter = (VkPresenter *)0;

    vk = (VkPresenter *)calloc(1u, sizeof(VkPresenter));
    if (!vk) {
        return PR_ERR_OOM;
    }

    pr_output_policy_default(&policy);
    memset(&desc, 0, sizeof(desc));
    desc.backend_kind = PR_BACKEND_VULKAN;
    desc.surface.platform = PR_PLATFORM_WIN32;
    desc.surface.handle.win32.hwnd = native_window;
    desc.output_width = width;
    desc.output_height = height;
    desc.policy = policy;

    rc = pr_presenter_create(&vk->presenter, &desc);
    if (rc != PR_OK) {
        free(vk);
        return rc;
    }

    *out_presenter = vk;
    return PR_OK;
}

VkPresenter *vk_presenter_create(void *native_window)
{
    VkPresenter *presenter;
    int rc;

    presenter = (VkPresenter *)0;
    rc = vk_presenter_create_sized(&presenter, native_window, 640, 480);
    if (rc != PR_OK) {
        return (VkPresenter *)0;
    }

    return presenter;
}

void vk_presenter_destroy(VkPresenter *presenter)
{
    if (!presenter) {
        return;
    }

    if (presenter->presenter) {
        pr_presenter_destroy(presenter->presenter);
    }
    free(presenter);
}

int vk_presenter_resize(VkPresenter *presenter, int width, int height)
{
    if (!presenter || !presenter->presenter) {
        return PR_ERR_INVALID_ARG;
    }

    return pr_presenter_resize(presenter->presenter, width, height);
}

int vk_presenter_present(VkPresenter *presenter,
                         const pr_u32 *src_00rrggbb,
                         int src_w,
                         int src_h)
{
    PR_FrameDesc frame;

    if (!presenter || !presenter->presenter || !src_00rrggbb) {
        return PR_ERR_INVALID_ARG;
    }
    if (src_w <= 0 || src_h <= 0) {
        return PR_ERR_INVALID_ARG;
    }

    frame.pixels = src_00rrggbb;
    frame.width = src_w;
    frame.height = src_h;
    frame.stride_bytes = src_w * 4;
    frame.format = PR_PIXEL_XRGB8888;

    return pr_presenter_present(presenter->presenter, &frame, (const PR_CommandList *)0);
}

int vk_presenter_is_ready(const VkPresenter *presenter)
{
    return (presenter && presenter->presenter) ? 1 : 0;
}
