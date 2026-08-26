#include "../pr_internal.h"

static int pr_memory_get_target(PR_Presenter *presenter, PR_TargetDesc *out_target)
{
    if (!presenter || !out_target) {
        return PR_ERR_INVALID_ARG;
    }

    if (presenter->surface.platform != PR_PLATFORM_MEMORY) {
        return PR_ERR_PLATFORM;
    }

    out_target->pixels = presenter->surface.handle.memory.pixels;
    out_target->width = presenter->surface.handle.memory.width;
    out_target->height = presenter->surface.handle.memory.height;
    out_target->stride_bytes = presenter->surface.handle.memory.stride_bytes;
    out_target->format = presenter->surface.handle.memory.format;

    return pr_validate_target_desc(out_target) == 0 ? PR_OK : PR_ERR_INVALID_ARG;
}

static int pr_memory_create(PR_Presenter *presenter)
{
    PR_TargetDesc target;
    int rc;

    rc = pr_memory_get_target(presenter, &target);
    if (rc != PR_OK) {
        return rc;
    }

    presenter->caps.cpu_present = 1;
    presenter->caps.native_window = 0;
    presenter->caps.gpu_texture_upload = 0;
    presenter->caps.vsync_control = 0;
    presenter->caps.multi_instance = 1;
    presenter->caps.fixed_function_only = 0;
    presenter->caps.shader_postfx_ready = 0;
    presenter->caps.dirty_rect_present = 1;
    return PR_OK;
}

static void pr_memory_destroy(PR_Presenter *presenter)
{
    (void)presenter;
}

static int pr_memory_resize(PR_Presenter *presenter, int width, int height)
{
    PR_TargetDesc target;
    int rc;

    rc = pr_memory_get_target(presenter, &target);
    if (rc != PR_OK) {
        return rc;
    }

    if (width != target.width || height != target.height) {
        return PR_ERR_INVALID_ARG;
    }

    return PR_OK;
}

static int pr_memory_present(PR_Presenter *presenter, const PR_TargetDesc *stage)
{
    PR_TargetDesc target;
    int rc;

    if (!stage) {
        return PR_ERR_INVALID_ARG;
    }

    rc = pr_memory_get_target(presenter, &target);
    if (rc != PR_OK) {
        return rc;
    }

    return pr_copy_stage_to_target_postfx_region(stage, &target, (const PR_RectI *)0, &presenter->postfx) == 0 ? PR_OK : PR_ERR_PRESENT_FAILED;
}

static int pr_memory_present_region(PR_Presenter *presenter,
                                    const PR_TargetDesc *stage,
                                    const PR_RectI *region)
{
    PR_TargetDesc target;
    int rc;

    if (!stage) {
        return PR_ERR_INVALID_ARG;
    }

    rc = pr_memory_get_target(presenter, &target);
    if (rc != PR_OK) {
        return rc;
    }

    return pr_copy_stage_to_target_postfx_region(stage, &target, region, &presenter->postfx) == 0 ? PR_OK : PR_ERR_PRESENT_FAILED;
}


static int pr_memory_present_regions(PR_Presenter *presenter,
                                     const PR_TargetDesc *stage,
                                     const PR_RectI *regions,
                                     int region_count)
{
    int i;
    int rc;

    if (!stage) {
        return PR_ERR_INVALID_ARG;
    }
    if (!regions || region_count <= 0) {
        return pr_memory_present(presenter, stage);
    }

    for (i = 0; i < region_count; ++i) {
        rc = pr_memory_present_region(presenter, stage, &regions[i]);
        if (rc != PR_OK) {
            return rc;
        }
    }

    return PR_OK;
}

const PR_BackendOps *pr_backend_ops_memory(void)
{
    static const PR_BackendOps ops = {
        "memory",
        pr_memory_create,
        pr_memory_destroy,
        pr_memory_resize,
        pr_memory_present,
        pr_memory_present_region,
        pr_memory_present_regions
    };

    return &ops;
}
