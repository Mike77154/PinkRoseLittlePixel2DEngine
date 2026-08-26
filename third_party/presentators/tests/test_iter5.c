#include "../include/presentators/presentators.h"

#include <string.h>

static int create_memory_presenter(PR_Presenter **out_presenter,
                                   pr_u32 *pixels,
                                   int width,
                                   int height,
                                   int tile_width,
                                   int tile_height)
{
    PR_PresenterDesc desc;
    PR_OutputPolicy policy;

    if (!out_presenter || !pixels || width <= 0 || height <= 0) {
        return PR_ERR_INVALID_ARG;
    }

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_STRETCH;
    memset(&desc, 0, sizeof(desc));
    desc.backend_kind = PR_BACKEND_MEMORY;
    desc.surface.platform = PR_PLATFORM_MEMORY;
    desc.surface.handle.memory.pixels = pixels;
    desc.surface.handle.memory.width = width;
    desc.surface.handle.memory.height = height;
    desc.surface.handle.memory.stride_bytes = width * 4;
    desc.surface.handle.memory.format = PR_PIXEL_ARGB8888;
    desc.output_width = width;
    desc.output_height = height;
    desc.policy = policy;
    desc.tile_width = tile_width;
    desc.tile_height = tile_height;
    return pr_presenter_create(out_presenter, &desc);
}

static int test_present_sampler_policy_roundtrip(void)
{
    pr_u32 dst[4];
    PR_Presenter *presenter;
    PR_OutputPolicy policy;
    int rc;

    memset(dst, 0, sizeof(dst));
    presenter = (PR_Presenter *)0;
    rc = create_memory_presenter(&presenter, dst, 2, 2, 1, 1);
    if (rc != PR_OK) {
        return 101;
    }

    memset(&policy, 0, sizeof(policy));
    pr_presenter_get_policy(presenter, &policy);
    if (policy.present_sampler != PR_SAMPLER_FROM_FILTER) {
        pr_presenter_destroy(presenter);
        return 102;
    }

    policy.present_sampler = PR_SAMPLER_LINEAR;
    rc = pr_presenter_set_policy(presenter, &policy);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        return 103;
    }

    memset(&policy, 0, sizeof(policy));
    pr_presenter_get_policy(presenter, &policy);
    pr_presenter_destroy(presenter);
    if (policy.present_sampler != PR_SAMPLER_LINEAR) {
        return 104;
    }

    return 0;
}

static int test_memory_postfx(void)
{
    pr_u32 dst[4];
    pr_u32 src[4];
    PR_Presenter *presenter;
    PR_FrameDesc frame;
    PR_PostFXDesc postfx;
    int rc;

    memset(dst, 0, sizeof(dst));
    src[0] = 0xFF204060u;
    src[1] = 0xFF204060u;
    src[2] = 0xFF204060u;
    src[3] = 0xFF204060u;

    presenter = (PR_Presenter *)0;
    rc = create_memory_presenter(&presenter, dst, 2, 2, 1, 1);
    if (rc != PR_OK) {
        return 201;
    }

    pr_postfx_desc_default(&postfx);
    postfx.enabled = 1;
    postfx.saturation = 0;
    postfx.scanline_strength = PR_FIXED_HALF;
    rc = pr_presenter_set_postfx(presenter, &postfx);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        return 202;
    }

    memset(&postfx, 0, sizeof(postfx));
    pr_presenter_get_postfx(presenter, &postfx);
    if (!postfx.enabled || postfx.saturation != 0 || postfx.scanline_strength != PR_FIXED_HALF) {
        pr_presenter_destroy(presenter);
        return 203;
    }

    frame.pixels = src;
    frame.width = 2;
    frame.height = 2;
    frame.stride_bytes = 8;
    frame.format = PR_PIXEL_ARGB8888;
    rc = pr_presenter_present(presenter, &frame, (const PR_CommandList *)0);
    pr_presenter_destroy(presenter);
    if (rc != PR_OK) {
        return 204;
    }

    if (dst[0] != 0xFF3A3A3Au || dst[1] != 0xFF3A3A3Au) {
        return 205;
    }
    if (dst[2] != 0xFF1D1D1Du || dst[3] != 0xFF1D1D1Du) {
        return 206;
    }

    return 0;
}

static int test_tile_binned_execution_order(void)
{
    pr_u32 dst[16];
    PR_Presenter *presenter;
    PR_CommandBuffer buffer;
    PR_CommandList list;
    int rc;

    memset(dst, 0, sizeof(dst));
    presenter = (PR_Presenter *)0;
    rc = create_memory_presenter(&presenter, dst, 4, 4, 2, 2);
    if (rc != PR_OK) {
        return 301;
    }

    pr_command_buffer_init(&buffer);
    rc = pr_command_buffer_push_clear(&buffer, 0xFF000000u);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        pr_command_buffer_destroy(&buffer);
        return 302;
    }
    rc = pr_command_buffer_push_fill_rect(&buffer,
                                          pr_fixed_from_int(0),
                                          pr_fixed_from_int(0),
                                          pr_fixed_from_int(4),
                                          pr_fixed_from_int(4),
                                          0xFF0000FFu);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        pr_command_buffer_destroy(&buffer);
        return 303;
    }
    rc = pr_command_buffer_push_fill_rect(&buffer,
                                          pr_fixed_from_int(1),
                                          pr_fixed_from_int(1),
                                          pr_fixed_from_int(2),
                                          pr_fixed_from_int(2),
                                          0xFFFF0000u);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        pr_command_buffer_destroy(&buffer);
        return 304;
    }
    rc = pr_command_buffer_push_fill_rect(&buffer,
                                          pr_fixed_from_int(0),
                                          pr_fixed_from_int(0),
                                          pr_fixed_from_int(1),
                                          pr_fixed_from_int(1),
                                          0xFF00FF00u);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        pr_command_buffer_destroy(&buffer);
        return 305;
    }
    rc = pr_command_buffer_push_fill_rect(&buffer,
                                          pr_fixed_from_int(3),
                                          pr_fixed_from_int(0),
                                          pr_fixed_from_int(1),
                                          pr_fixed_from_int(1),
                                          0xFFFF00FFu);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        pr_command_buffer_destroy(&buffer);
        return 306;
    }
    rc = pr_command_buffer_push_fill_rect(&buffer,
                                          pr_fixed_from_int(0),
                                          pr_fixed_from_int(3),
                                          pr_fixed_from_int(1),
                                          pr_fixed_from_int(1),
                                          0xFFFFFF00u);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        pr_command_buffer_destroy(&buffer);
        return 307;
    }
    rc = pr_command_buffer_push_fill_rect(&buffer,
                                          pr_fixed_from_int(3),
                                          pr_fixed_from_int(3),
                                          pr_fixed_from_int(1),
                                          pr_fixed_from_int(1),
                                          0xFFFFFFFFu);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        pr_command_buffer_destroy(&buffer);
        return 308;
    }
    rc = pr_command_buffer_push_line(&buffer,
                                     pr_fixed_from_int(0),
                                     pr_fixed_from_int(2),
                                     pr_fixed_from_int(3),
                                     pr_fixed_from_int(2),
                                     0xFF00FFFFu);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        pr_command_buffer_destroy(&buffer);
        return 309;
    }
    rc = pr_command_buffer_push_line(&buffer,
                                     pr_fixed_from_int(2),
                                     pr_fixed_from_int(0),
                                     pr_fixed_from_int(2),
                                     pr_fixed_from_int(3),
                                     0xFF808080u);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        pr_command_buffer_destroy(&buffer);
        return 310;
    }

    pr_command_buffer_to_list(&buffer, &list);
    rc = pr_presenter_present(presenter, (const PR_FrameDesc *)0, &list);
    pr_command_buffer_destroy(&buffer);
    pr_presenter_destroy(presenter);
    if (rc != PR_OK) {
        return 311;
    }

    if (dst[0] != 0xFF00FF00u) {
        return 312;
    }
    if (dst[1] != 0xFF0000FFu) {
        return 313;
    }
    if (dst[2] != 0xFF808080u) {
        return 314;
    }
    if (dst[3] != 0xFFFF00FFu) {
        return 315;
    }
    if (dst[1 + (1 * 4)] != 0xFFFF0000u) {
        return 316;
    }
    if (dst[0 + (2 * 4)] != 0xFF00FFFFu) {
        return 317;
    }
    if (dst[2 + (2 * 4)] != 0xFF808080u) {
        return 318;
    }
    if (dst[0 + (3 * 4)] != 0xFFFFFF00u) {
        return 319;
    }
    if (dst[3 + (3 * 4)] != 0xFFFFFFFFu) {
        return 320;
    }

    return 0;
}

int main(void)
{
    int rc;

    rc = test_present_sampler_policy_roundtrip();
    if (rc != 0) {
        return rc;
    }

    rc = test_memory_postfx();
    if (rc != 0) {
        return rc;
    }

    rc = test_tile_binned_execution_order();
    if (rc != 0) {
        return rc;
    }

    return 0;
}
