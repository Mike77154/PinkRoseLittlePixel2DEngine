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

static int rect_equals(const PR_RectI *rect, int x, int y, int w, int h)
{
    return rect->x == x && rect->y == y && rect->w == w && rect->h == h;
}

static int test_tile_dirty_tracking(void)
{
    pr_u32 dst[32];
    pr_u32 src[32];
    PR_Presenter *presenter;
    PR_FrameDesc frame;
    PR_Command commands[2];
    PR_CommandList list;
    PR_RectI rect;
    int rc;
    int count;
    int found_a;
    int found_b;
    int i;

    for (i = 0; i < 32; ++i) {
        dst[i] = 0u;
        src[i] = 0xFF202040u;
    }

    presenter = (PR_Presenter *)0;
    rc = create_memory_presenter(&presenter, dst, 8, 4, 2, 2);
    if (rc != PR_OK) {
        return 101;
    }

    frame.pixels = src;
    frame.width = 8;
    frame.height = 4;
    frame.stride_bytes = 32;
    frame.format = PR_PIXEL_ARGB8888;
    rc = pr_presenter_present(presenter, &frame, (const PR_CommandList *)0);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        return 102;
    }

    memset(commands, 0, sizeof(commands));
    commands[0].kind = PR_CMD_FILL_RECT;
    commands[0].u.fill_rect.x = pr_fixed_from_int(1);
    commands[0].u.fill_rect.y = pr_fixed_from_int(1);
    commands[0].u.fill_rect.w = pr_fixed_from_int(1);
    commands[0].u.fill_rect.h = pr_fixed_from_int(1);
    commands[0].u.fill_rect.color = 0xFFFF0000u;

    commands[1].kind = PR_CMD_FILL_RECT;
    commands[1].u.fill_rect.x = pr_fixed_from_int(5);
    commands[1].u.fill_rect.y = pr_fixed_from_int(3);
    commands[1].u.fill_rect.w = pr_fixed_from_int(1);
    commands[1].u.fill_rect.h = pr_fixed_from_int(1);
    commands[1].u.fill_rect.color = 0xFF00FF00u;

    list.items = commands;
    list.count = 2;

    rc = pr_presenter_present_ex(presenter,
                                 (const PR_FrameDesc *)0,
                                 &list,
                                 PR_PRESENT_KEEP_STAGE);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        return 103;
    }

    count = pr_presenter_get_dirty_tile_count(presenter);
    if (count != 2) {
        pr_presenter_destroy(presenter);
        return 104;
    }

    found_a = 0;
    found_b = 0;
    for (i = 0; i < count; ++i) {
        if (!pr_presenter_get_dirty_tile_rect_at(presenter, i, &rect)) {
            pr_presenter_destroy(presenter);
            return 105;
        }
        if (rect_equals(&rect, 0, 0, 2, 2)) {
            found_a = 1;
        }
        if (rect_equals(&rect, 4, 2, 2, 2)) {
            found_b = 1;
        }
    }

    pr_presenter_destroy(presenter);
    if (!found_a || !found_b) {
        return 106;
    }
    if (dst[1 + (1 * 8)] != 0xFFFF0000u) {
        return 107;
    }
    if (dst[5 + (3 * 8)] != 0xFF00FF00u) {
        return 108;
    }

    return 0;
}

static int test_tile_size_api(void)
{
    pr_u32 dst[4];
    PR_Presenter *presenter;
    int rc;
    int tile_w;
    int tile_h;

    memset(dst, 0, sizeof(dst));
    presenter = (PR_Presenter *)0;
    rc = create_memory_presenter(&presenter, dst, 2, 2, 0, 0);
    if (rc != PR_OK) {
        return 201;
    }

    tile_w = 0;
    tile_h = 0;
    pr_presenter_get_tile_size(presenter, &tile_w, &tile_h);
    if (tile_w <= 0 || tile_h <= 0) {
        pr_presenter_destroy(presenter);
        return 202;
    }

    rc = pr_presenter_set_tile_size(presenter, 1, 2);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        return 203;
    }

    tile_w = 0;
    tile_h = 0;
    pr_presenter_get_tile_size(presenter, &tile_w, &tile_h);
    pr_presenter_destroy(presenter);
    if (tile_w != 1 || tile_h != 2) {
        return 204;
    }

    return 0;
}

int main(void)
{
    int rc;

    rc = test_tile_dirty_tracking();
    if (rc != 0) {
        return rc;
    }

    rc = test_tile_size_api();
    if (rc != 0) {
        return rc;
    }

    return 0;
}
