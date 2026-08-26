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

static int test_command_batch_planner(void)
{
    PR_CommandBuffer buffer;
    PR_CommandList list;
    PR_CommandBatchDesc batches[8];
    pr_u32 src_pixels[4];
    PR_FrameDesc src_frame;
    int total_batches;
    int rc;

    src_pixels[0] = 0xFF102030u;
    src_pixels[1] = 0xFF203040u;
    src_pixels[2] = 0xFF304050u;
    src_pixels[3] = 0xFF405060u;
    src_frame.pixels = src_pixels;
    src_frame.width = 2;
    src_frame.height = 2;
    src_frame.stride_bytes = 8;
    src_frame.format = PR_PIXEL_ARGB8888;

    pr_command_buffer_init(&buffer);
    rc = pr_command_buffer_push_fill_rect(&buffer,
                                          pr_fixed_from_int(0),
                                          pr_fixed_from_int(0),
                                          pr_fixed_from_int(1),
                                          pr_fixed_from_int(1),
                                          0xFFFF0000u);
    if (rc != PR_OK) {
        pr_command_buffer_destroy(&buffer);
        return 101;
    }
    rc = pr_command_buffer_push_fill_rect(&buffer,
                                          pr_fixed_from_int(1),
                                          pr_fixed_from_int(0),
                                          pr_fixed_from_int(1),
                                          pr_fixed_from_int(1),
                                          0xFFFF0000u);
    if (rc != PR_OK) {
        pr_command_buffer_destroy(&buffer);
        return 102;
    }
    rc = pr_command_buffer_push_fill_rect(&buffer,
                                          pr_fixed_from_int(0),
                                          pr_fixed_from_int(1),
                                          pr_fixed_from_int(1),
                                          pr_fixed_from_int(1),
                                          0xFF0000FFu);
    if (rc != PR_OK) {
        pr_command_buffer_destroy(&buffer);
        return 103;
    }
    rc = pr_command_buffer_push_blit(&buffer,
                                     &src_frame,
                                     pr_fixed_from_int(0),
                                     pr_fixed_from_int(2),
                                     pr_fixed_from_int(2),
                                     pr_fixed_from_int(2),
                                     0xFFFFFFFFu,
                                     PR_FILTER_NEAREST);
    if (rc != PR_OK) {
        pr_command_buffer_destroy(&buffer);
        return 104;
    }
    rc = pr_command_buffer_push_blit(&buffer,
                                     &src_frame,
                                     pr_fixed_from_int(2),
                                     pr_fixed_from_int(2),
                                     pr_fixed_from_int(2),
                                     pr_fixed_from_int(2),
                                     0xFFFFFFFFu,
                                     PR_FILTER_NEAREST);
    if (rc != PR_OK) {
        pr_command_buffer_destroy(&buffer);
        return 105;
    }

    pr_command_buffer_to_list(&buffer, &list);
    total_batches = 0;
    rc = pr_command_list_build_batches(&list, batches, 8, &total_batches);
    pr_command_buffer_destroy(&buffer);
    if (rc != PR_OK) {
        return 106;
    }
    if (total_batches != 3) {
        return 107;
    }
    if (batches[0].kind != PR_CMD_FILL_RECT ||
        batches[0].material_class != PR_MATERIAL_SOLID_COLOR ||
        batches[0].first_index != 0 ||
        batches[0].count != 2) {
        return 108;
    }
    if (batches[1].kind != PR_CMD_FILL_RECT ||
        batches[1].count != 1) {
        return 109;
    }
    if (batches[2].kind != PR_CMD_BLIT ||
        batches[2].material_class != PR_MATERIAL_TEXTURE_NEAREST ||
        batches[2].first_index != 3 ||
        batches[2].count != 2) {
        return 110;
    }

    return 0;
}

static int test_batched_execution(void)
{
    PR_CommandBuffer buffer;
    PR_CommandList list;
    PR_Presenter *presenter;
    PR_FrameDesc src_frame;
    pr_u32 dst[16];
    pr_u32 src[4];
    int rc;

    memset(dst, 0, sizeof(dst));
    src[0] = 0xFF00FF00u;
    src[1] = 0xFF00FF00u;
    src[2] = 0xFF00FF00u;
    src[3] = 0xFF00FF00u;
    src_frame.pixels = src;
    src_frame.width = 2;
    src_frame.height = 2;
    src_frame.stride_bytes = 8;
    src_frame.format = PR_PIXEL_ARGB8888;

    presenter = (PR_Presenter *)0;
    rc = create_memory_presenter(&presenter, dst, 4, 4, 2, 2);
    if (rc != PR_OK) {
        return 201;
    }

    pr_command_buffer_init(&buffer);
    rc = pr_command_buffer_push_clear(&buffer, 0xFF000000u);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        pr_command_buffer_destroy(&buffer);
        return 202;
    }
    rc = pr_command_buffer_push_fill_rect(&buffer,
                                          pr_fixed_from_int(0),
                                          pr_fixed_from_int(0),
                                          pr_fixed_from_int(2),
                                          pr_fixed_from_int(1),
                                          0xFFFF0000u);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        pr_command_buffer_destroy(&buffer);
        return 203;
    }
    rc = pr_command_buffer_push_fill_rect(&buffer,
                                          pr_fixed_from_int(0),
                                          pr_fixed_from_int(1),
                                          pr_fixed_from_int(1),
                                          pr_fixed_from_int(1),
                                          0xFFFF0000u);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        pr_command_buffer_destroy(&buffer);
        return 204;
    }
    rc = pr_command_buffer_push_blit(&buffer,
                                     &src_frame,
                                     pr_fixed_from_int(2),
                                     pr_fixed_from_int(2),
                                     pr_fixed_from_int(1),
                                     pr_fixed_from_int(1),
                                     0xFFFFFFFFu,
                                     PR_FILTER_NEAREST);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        pr_command_buffer_destroy(&buffer);
        return 205;
    }
    rc = pr_command_buffer_push_blit(&buffer,
                                     &src_frame,
                                     pr_fixed_from_int(3),
                                     pr_fixed_from_int(3),
                                     pr_fixed_from_int(1),
                                     pr_fixed_from_int(1),
                                     0xFFFFFFFFu,
                                     PR_FILTER_NEAREST);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        pr_command_buffer_destroy(&buffer);
        return 206;
    }

    pr_command_buffer_to_list(&buffer, &list);
    rc = pr_presenter_present(presenter, (const PR_FrameDesc *)0, &list);
    pr_command_buffer_destroy(&buffer);
    pr_presenter_destroy(presenter);
    if (rc != PR_OK) {
        return 207;
    }
    if (dst[0] != 0xFFFF0000u || dst[1] != 0xFFFF0000u || dst[4] != 0xFFFF0000u) {
        return 208;
    }
    if (dst[10] != 0xFF00FF00u || dst[15] != 0xFF00FF00u) {
        return 209;
    }
    if (dst[5] != 0xFF000000u) {
        return 210;
    }

    return 0;
}

static int test_d3d11_probe_metadata(void)
{
    PR_BackendInfo info;
    int rc;

    memset(&info, 0, sizeof(info));
    rc = pr_backend_probe(PR_BACKEND_WIN32_D3D11,
                          (const PR_NativeSurface *)0,
                          &info);
    if (rc != PR_OK) {
        return 301;
    }
    if (!info.caps.shader_postfx_ready) {
        return 302;
    }
    if (!info.caps.dirty_rect_present) {
        return 303;
    }

    return 0;
}

int main(void)
{
    int rc;

    rc = test_command_batch_planner();
    if (rc != 0) {
        return rc;
    }

    rc = test_batched_execution();
    if (rc != 0) {
        return rc;
    }

    rc = test_d3d11_probe_metadata();
    if (rc != 0) {
        return rc;
    }

    return 0;
}
