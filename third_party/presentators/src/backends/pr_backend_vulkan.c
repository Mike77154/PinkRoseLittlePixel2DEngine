#include "../pr_internal.h"

static int pr_vk_create(PR_Presenter *presenter)
{
    if (!presenter) {
        return PR_ERR_INVALID_ARG;
    }

    presenter->caps.cpu_present = 0;
    presenter->caps.native_window = 1;
    presenter->caps.gpu_texture_upload = 1;
    presenter->caps.vsync_control = 1;
    presenter->caps.multi_instance = 1;
    presenter->caps.fixed_function_only = 0;
    presenter->caps.shader_postfx_ready = 1;

    return PR_ERR_UNSUPPORTED;
}

static void pr_vk_destroy(PR_Presenter *presenter)
{
    (void)presenter;
}

static int pr_vk_resize(PR_Presenter *presenter, int width, int height)
{
    (void)presenter;
    (void)width;
    (void)height;
    return PR_ERR_UNSUPPORTED;
}

static int pr_vk_present(PR_Presenter *presenter, const PR_TargetDesc *stage)
{
    (void)presenter;
    (void)stage;
    return PR_ERR_UNSUPPORTED;
}

const PR_BackendOps *pr_backend_ops_vulkan(void)
{
    static const PR_BackendOps ops = {
        "vulkan-scaffold",
        pr_vk_create,
        pr_vk_destroy,
        pr_vk_resize,
        pr_vk_present,
        (int (*)(PR_Presenter *, const PR_TargetDesc *, const PR_RectI *))0,
        (int (*)(PR_Presenter *, const PR_TargetDesc *, const PR_RectI *, int))0
    };

    return &ops;
}
