#include "../pr_internal.h"

static int pr_null_create(PR_Presenter *presenter)
{
    if (!presenter) {
        return PR_ERR_INVALID_ARG;
    }

    presenter->caps.cpu_present = 1;
    presenter->caps.native_window = 0;
    presenter->caps.gpu_texture_upload = 0;
    presenter->caps.vsync_control = 0;
    presenter->caps.multi_instance = 1;
    presenter->caps.fixed_function_only = 0;
    presenter->caps.shader_postfx_ready = 0;
    return PR_OK;
}

static void pr_null_destroy(PR_Presenter *presenter)
{
    (void)presenter;
}

static int pr_null_resize(PR_Presenter *presenter, int width, int height)
{
    (void)presenter;
    (void)width;
    (void)height;
    return PR_OK;
}

static int pr_null_present(PR_Presenter *presenter, const PR_TargetDesc *stage)
{
    (void)presenter;
    (void)stage;
    return PR_OK;
}

static int pr_null_present_region(PR_Presenter *presenter,
                                  const PR_TargetDesc *stage,
                                  const PR_RectI *region)
{
    (void)presenter;
    (void)stage;
    (void)region;
    return PR_OK;
}


static int pr_null_present_regions(PR_Presenter *presenter,
                                   const PR_TargetDesc *stage,
                                   const PR_RectI *regions,
                                   int region_count)
{
    (void)regions;
    (void)region_count;
    return pr_null_present(presenter, stage);
}

const PR_BackendOps *pr_backend_ops_null(void)
{
    static const PR_BackendOps ops = {
        "null",
        pr_null_create,
        pr_null_destroy,
        pr_null_resize,
        pr_null_present,
        pr_null_present_region,
        pr_null_present_regions
    };

    return &ops;
}
