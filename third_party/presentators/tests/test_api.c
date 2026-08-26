#include "../include/presentators/presentators.h"

#include <string.h>

static int test_result_strings(void)
{
    if (strcmp(pr_result_string(PR_OK), "ok") != 0) {
        return 101;
    }
    if (strcmp(pr_result_string(PR_ERR_UNSUPPORTED), "unsupported") != 0) {
        return 102;
    }
    if (strcmp(pr_result_string(PR_ERR_DEVICE_LOST), "device lost") != 0) {
        return 103;
    }

    return 0;
}

static int test_backend_probe_null(void)
{
    PR_NativeSurface surface;
    PR_BackendInfo info;
    int rc;

    memset(&surface, 0, sizeof(surface));
    surface.platform = PR_PLATFORM_NONE;

    rc = pr_backend_probe(PR_BACKEND_NULL, &surface, &info);
    if (rc != PR_OK) {
        return 201;
    }
    if (!info.compiled || !info.available || !info.surface_supported) {
        return 202;
    }
    if (!info.caps.cpu_present || info.caps.native_window) {
        return 203;
    }
    if (info.caps.dirty_rect_present) {
        return 204;
    }

    return 0;
}

static int test_backend_probe_memory(void)
{
    pr_u32 pixels[4];
    PR_NativeSurface surface;
    PR_BackendInfo info;
    int rc;

    memset(pixels, 0, sizeof(pixels));
    memset(&surface, 0, sizeof(surface));
    surface.platform = PR_PLATFORM_MEMORY;
    surface.handle.memory.pixels = pixels;
    surface.handle.memory.width = 2;
    surface.handle.memory.height = 2;
    surface.handle.memory.stride_bytes = 8;
    surface.handle.memory.format = PR_PIXEL_ARGB8888;

    rc = pr_backend_probe(PR_BACKEND_MEMORY, &surface, &info);
    if (rc != PR_OK) {
        return 301;
    }
    if (!info.compiled || !info.available || !info.surface_supported) {
        return 302;
    }
    if (!info.caps.cpu_present || info.caps.native_window) {
        return 303;
    }
    if (!info.caps.dirty_rect_present) {
        return 304;
    }

    return 0;
}


static int test_backend_probe_d3d11_metadata(void)
{
    PR_NativeSurface surface;
    PR_BackendInfo info;
    int rc;

    memset(&surface, 0, sizeof(surface));
    surface.platform = PR_PLATFORM_WIN32;
    surface.handle.win32.hwnd = (void *)1;

    if (strcmp(pr_backend_name(PR_BACKEND_WIN32_D3D11), "win32-d3d11") != 0) {
        return 351;
    }

    rc = pr_backend_probe(PR_BACKEND_WIN32_D3D11, &surface, &info);
    if (rc != PR_OK) {
        return 352;
    }
    if (!info.caps.native_window || !info.caps.gpu_texture_upload) {
        return 353;
    }
    if (info.caps.fixed_function_only || !info.caps.shader_postfx_ready) {
        return 354;
    }

    return 0;
}

static int test_vulkan_scaffold_is_rejected(void)
{
    PR_Presenter *presenter;
    PR_PresenterDesc desc;
    PR_OutputPolicy policy;
    int rc;

    presenter = (PR_Presenter *)0;
    pr_output_policy_default(&policy);
    memset(&desc, 0, sizeof(desc));
    desc.backend_kind = PR_BACKEND_VULKAN;
    desc.surface.platform = PR_PLATFORM_WIN32;
    desc.surface.handle.win32.hwnd = (void *)1;
    desc.output_width = 16;
    desc.output_height = 16;
    desc.policy = policy;

    rc = pr_presenter_create(&presenter, &desc);
    if (rc != PR_ERR_UNSUPPORTED) {
        return 401;
    }
    if (presenter != (PR_Presenter *)0) {
        return 402;
    }

    return 0;
}

static int test_headless_null_presenter(void)
{
    PR_Presenter *presenter;
    PR_PresenterDesc desc;
    PR_OutputPolicy policy;
    pr_u32 pixel;
    PR_FrameDesc frame;
    int rc;

    presenter = (PR_Presenter *)0;
    pixel = 0xFF123456u;
    pr_output_policy_default(&policy);
    memset(&desc, 0, sizeof(desc));
    desc.backend_kind = PR_BACKEND_NULL;
    desc.surface.platform = PR_PLATFORM_NONE;
    desc.output_width = 4;
    desc.output_height = 4;
    desc.policy = policy;

    rc = pr_presenter_create(&presenter, &desc);
    if (rc != PR_OK || !presenter) {
        return 501;
    }

    frame.pixels = &pixel;
    frame.width = 1;
    frame.height = 1;
    frame.stride_bytes = 4;
    frame.format = PR_PIXEL_ARGB8888;

    rc = pr_presenter_present(presenter, &frame, (const PR_CommandList *)0);
    pr_presenter_destroy(presenter);
    if (rc != PR_OK) {
        return 502;
    }

    return 0;
}

static int create_memory_presenter(PR_Presenter **out_presenter, pr_u32 *pixels)
{
    PR_PresenterDesc desc;
    PR_OutputPolicy policy;

    if (!out_presenter || !pixels) {
        return PR_ERR_INVALID_ARG;
    }

    pr_output_policy_default(&policy);
    memset(&desc, 0, sizeof(desc));
    desc.backend_kind = PR_BACKEND_MEMORY;
    desc.surface.platform = PR_PLATFORM_MEMORY;
    desc.surface.handle.memory.pixels = pixels;
    desc.surface.handle.memory.width = 2;
    desc.surface.handle.memory.height = 2;
    desc.surface.handle.memory.stride_bytes = 8;
    desc.surface.handle.memory.format = PR_PIXEL_ARGB8888;
    desc.output_width = 2;
    desc.output_height = 2;
    desc.policy = policy;

    return pr_presenter_create(out_presenter, &desc);
}

static int test_memory_resize_failure_preserves_presenter(void)
{
    PR_Presenter *presenter;
    pr_u32 dst[4];
    pr_u32 src[4];
    PR_FrameDesc frame;
    int rc;

    memset(dst, 0, sizeof(dst));
    src[0] = 0xFFFF0000u;
    src[1] = 0xFF00FF00u;
    src[2] = 0xFF0000FFu;
    src[3] = 0xFFFFFFFFu;

    presenter = (PR_Presenter *)0;
    rc = create_memory_presenter(&presenter, dst);
    if (rc != PR_OK) {
        return 601;
    }

    rc = pr_presenter_resize(presenter, 3, 2);
    if (rc != PR_ERR_INVALID_ARG) {
        pr_presenter_destroy(presenter);
        return 602;
    }

    frame.pixels = src;
    frame.width = 2;
    frame.height = 2;
    frame.stride_bytes = 8;
    frame.format = PR_PIXEL_ARGB8888;

    rc = pr_presenter_present(presenter, &frame, (const PR_CommandList *)0);
    pr_presenter_destroy(presenter);
    if (rc != PR_OK) {
        return 603;
    }

    if (dst[0] != src[0] || dst[3] != src[3]) {
        return 604;
    }

    return 0;
}

static int test_present_ex_keep_stage_and_dirty_rect(void)
{
    pr_u32 dst[16];
    pr_u32 src[16];
    PR_Presenter *presenter;
    PR_OutputPolicy policy;
    PR_PresenterDesc desc;
    PR_FrameDesc frame;
    PR_Command cmd;
    PR_CommandList list;
    PR_RectI dirty;
    int dirty_valid;
    int rc;
    int i;

    for (i = 0; i < 16; ++i) {
        dst[i] = 0u;
        src[i] = 0xFF0000FFu;
    }

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_STRETCH;

    memset(&desc, 0, sizeof(desc));
    desc.backend_kind = PR_BACKEND_MEMORY;
    desc.surface.platform = PR_PLATFORM_MEMORY;
    desc.surface.handle.memory.pixels = dst;
    desc.surface.handle.memory.width = 4;
    desc.surface.handle.memory.height = 4;
    desc.surface.handle.memory.stride_bytes = 16;
    desc.surface.handle.memory.format = PR_PIXEL_ARGB8888;
    desc.output_width = 4;
    desc.output_height = 4;
    desc.policy = policy;

    presenter = (PR_Presenter *)0;
    rc = pr_presenter_create(&presenter, &desc);
    if (rc != PR_OK) {
        return 701;
    }

    frame.pixels = src;
    frame.width = 4;
    frame.height = 4;
    frame.stride_bytes = 16;
    frame.format = PR_PIXEL_ARGB8888;

    rc = pr_presenter_present(presenter, &frame, (const PR_CommandList *)0);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        return 702;
    }

    memset(&cmd, 0, sizeof(cmd));
    cmd.kind = PR_CMD_FILL_RECT;
    cmd.u.fill_rect.x = pr_fixed_from_int(1);
    cmd.u.fill_rect.y = pr_fixed_from_int(1);
    cmd.u.fill_rect.w = pr_fixed_from_int(2);
    cmd.u.fill_rect.h = pr_fixed_from_int(2);
    cmd.u.fill_rect.color = 0xFFFF0000u;
    list.items = &cmd;
    list.count = 1;

    rc = pr_presenter_present_ex(presenter,
                                 (const PR_FrameDesc *)0,
                                 &list,
                                 PR_PRESENT_KEEP_STAGE);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        return 703;
    }

    dirty_valid = 0;
    memset(&dirty, 0, sizeof(dirty));
    pr_presenter_get_dirty_rect(presenter, &dirty, &dirty_valid);
    pr_presenter_destroy(presenter);

    if (!dirty_valid) {
        return 704;
    }
    if (dirty.x != 1 || dirty.y != 1 || dirty.w != 2 || dirty.h != 2) {
        return 705;
    }
    if (dst[0] != 0xFF0000FFu || dst[15] != 0xFF0000FFu) {
        return 706;
    }
    if (dst[5] != 0xFFFF0000u || dst[10] != 0xFFFF0000u) {
        return 707;
    }

    return 0;
}

int main(void)
{
    int rc;

    rc = test_result_strings();
    if (rc != 0) return rc;

    rc = test_backend_probe_null();
    if (rc != 0) return rc;

    rc = test_backend_probe_memory();
    if (rc != 0) return rc;

    rc = test_backend_probe_d3d11_metadata();
    if (rc != 0) return rc;

    rc = test_vulkan_scaffold_is_rejected();
    if (rc != 0) return rc;

    rc = test_headless_null_presenter();
    if (rc != 0) return rc;

    rc = test_memory_resize_failure_preserves_presenter();
    if (rc != 0) return rc;

    rc = test_present_ex_keep_stage_and_dirty_rect();
    if (rc != 0) return rc;

    return 0;
}
