#include "../include/presentators/presentators.h"

#include <string.h>

static pr_u32 pixel_at_frame(const PR_FrameDesc *frame, int x, int y)
{
    const pr_u8 *row;
    const pr_u32 *pixels;

    row = ((const pr_u8 *)frame->pixels) + ((size_t)y * (size_t)frame->stride_bytes);
    pixels = (const pr_u32 *)row;
    return pixels[x];
}

static pr_u32 pixel_at_buffer(const pr_u32 *pixels, int width, int x, int y)
{
    return pixels[(y * width) + x];
}

static int create_memory_presenter(PR_Presenter **out_presenter,
                                   void *pixels,
                                   int width,
                                   int height,
                                   const PR_OutputPolicy *policy)
{
    PR_PresenterDesc desc;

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
    desc.policy = *policy;
    return pr_presenter_create(out_presenter, &desc);
}

static int rect_equals(const PR_RectI *rect, int x, int y, int w, int h)
{
    return rect->x == x && rect->y == y && rect->w == w && rect->h == h;
}

static int test_compose_only_stage_frame(void)
{
    pr_u32 src[4];
    pr_u32 dst[16];
    PR_OutputPolicy policy;
    PR_Presenter *presenter;
    PR_FrameDesc frame;
    PR_FrameDesc stage;
    int rc;
    int i;

    src[0] = 0xFFFF0000u;
    src[1] = 0xFF00FF00u;
    src[2] = 0xFF0000FFu;
    src[3] = 0xFFFFFFFFu;
    memset(dst, 0, sizeof(dst));

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_STRETCH;
    policy.filter_mode = PR_FILTER_NEAREST;

    presenter = (PR_Presenter *)0;
    rc = create_memory_presenter(&presenter, dst, 4, 4, &policy);
    if (rc != PR_OK) {
        return 101;
    }

    frame.pixels = src;
    frame.width = 2;
    frame.height = 2;
    frame.stride_bytes = 8;
    frame.format = PR_PIXEL_ARGB8888;

    rc = pr_presenter_present_ex(presenter,
                                 &frame,
                                 (const PR_CommandList *)0,
                                 PR_PRESENT_COMPOSE_ONLY);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        return 102;
    }

    for (i = 0; i < 16; ++i) {
        if (dst[i] != 0u) {
            pr_presenter_destroy(presenter);
            return 103;
        }
    }

    memset(&stage, 0, sizeof(stage));
    pr_presenter_get_stage_frame(presenter, &stage);

    if (!stage.pixels || stage.width != 4 || stage.height != 4 || stage.format != PR_PIXEL_ARGB8888) {
        pr_presenter_destroy(presenter);
        return 104;
    }
    if (pixel_at_frame(&stage, 0, 0) != 0xFFFF0000u) {
        pr_presenter_destroy(presenter);
        return 105;
    }
    if (pixel_at_frame(&stage, 3, 0) != 0xFF00FF00u) {
        pr_presenter_destroy(presenter);
        return 106;
    }
    if (pixel_at_frame(&stage, 0, 3) != 0xFF0000FFu) {
        pr_presenter_destroy(presenter);
        return 107;
    }
    if (pixel_at_frame(&stage, 3, 3) != 0xFFFFFFFFu) {
        pr_presenter_destroy(presenter);
        return 108;
    }

    pr_presenter_destroy(presenter);
    return 0;
}

static int test_command_buffer_subrect_blit(void)
{
    pr_u32 atlas[8];
    pr_u32 dst[4];
    PR_OutputPolicy policy;
    PR_Presenter *presenter;
    PR_FrameDesc atlas_frame;
    PR_RectI rect;
    PR_CommandBuffer buffer;
    PR_CommandList list;
    int rc;

    atlas[0] = 0xFF110000u;
    atlas[1] = 0xFF220000u;
    atlas[2] = 0xFF0000AAu;
    atlas[3] = 0xFF0000BBu;
    atlas[4] = 0xFF330000u;
    atlas[5] = 0xFF440000u;
    atlas[6] = 0xFF0000CCu;
    atlas[7] = 0xFF0000DDu;
    memset(dst, 0, sizeof(dst));

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_STRETCH;
    policy.filter_mode = PR_FILTER_NEAREST;

    presenter = (PR_Presenter *)0;
    rc = create_memory_presenter(&presenter, dst, 2, 2, &policy);
    if (rc != PR_OK) {
        return 201;
    }

    atlas_frame.pixels = atlas;
    atlas_frame.width = 4;
    atlas_frame.height = 2;
    atlas_frame.stride_bytes = 16;
    atlas_frame.format = PR_PIXEL_ARGB8888;

    rect.x = 2;
    rect.y = 0;
    rect.w = 2;
    rect.h = 2;

    pr_command_buffer_init(&buffer);
    rc = pr_command_buffer_push_clear(&buffer, 0xFF000000u);
    if (rc != PR_OK) {
        pr_command_buffer_destroy(&buffer);
        pr_presenter_destroy(presenter);
        return 202;
    }
    rc = pr_command_buffer_push_blit_subrect(&buffer,
                                             &atlas_frame,
                                             &rect,
                                             0,
                                             0,
                                             pr_fixed_from_int(2),
                                             pr_fixed_from_int(2),
                                             0xFFFFFFFFu,
                                             PR_FILTER_NEAREST);
    if (rc != PR_OK) {
        pr_command_buffer_destroy(&buffer);
        pr_presenter_destroy(presenter);
        return 203;
    }

    pr_command_buffer_to_list(&buffer, &list);
    rc = pr_presenter_present(presenter, (const PR_FrameDesc *)0, &list);
    pr_command_buffer_destroy(&buffer);
    pr_presenter_destroy(presenter);
    if (rc != PR_OK) {
        return 204;
    }

    if (dst[0] != atlas[2] || dst[1] != atlas[3] || dst[2] != atlas[6] || dst[3] != atlas[7]) {
        return 205;
    }

    return 0;
}

static int test_multi_dirty_regions(void)
{
    pr_u32 dst[32];
    pr_u32 src[32];
    PR_OutputPolicy policy;
    PR_Presenter *presenter;
    PR_FrameDesc frame;
    PR_Command commands[2];
    PR_CommandList list;
    PR_RectI dirty;
    PR_RectI got;
    int rc;
    int count;
    int found_a;
    int found_b;
    int i;

    for (i = 0; i < 32; ++i) {
        dst[i] = 0u;
        src[i] = 0xFF0000FFu;
    }

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_STRETCH;
    policy.filter_mode = PR_FILTER_NEAREST;

    presenter = (PR_Presenter *)0;
    rc = create_memory_presenter(&presenter, dst, 8, 4, &policy);
    if (rc != PR_OK) {
        return 301;
    }

    frame.pixels = src;
    frame.width = 8;
    frame.height = 4;
    frame.stride_bytes = 32;
    frame.format = PR_PIXEL_ARGB8888;
    rc = pr_presenter_present(presenter, &frame, (const PR_CommandList *)0);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        return 302;
    }

    memset(commands, 0, sizeof(commands));
    commands[0].kind = PR_CMD_FILL_RECT;
    commands[0].u.fill_rect.x = 0;
    commands[0].u.fill_rect.y = 0;
    commands[0].u.fill_rect.w = pr_fixed_from_int(2);
    commands[0].u.fill_rect.h = pr_fixed_from_int(2);
    commands[0].u.fill_rect.color = 0xFFFF0000u;

    commands[1].kind = PR_CMD_FILL_RECT;
    commands[1].u.fill_rect.x = pr_fixed_from_int(6);
    commands[1].u.fill_rect.y = pr_fixed_from_int(2);
    commands[1].u.fill_rect.w = pr_fixed_from_int(2);
    commands[1].u.fill_rect.h = pr_fixed_from_int(2);
    commands[1].u.fill_rect.color = 0xFF00FF00u;

    list.items = commands;
    list.count = 2;

    rc = pr_presenter_present_ex(presenter,
                                 (const PR_FrameDesc *)0,
                                 &list,
                                 PR_PRESENT_KEEP_STAGE);
    if (rc != PR_OK) {
        pr_presenter_destroy(presenter);
        return 303;
    }

    pr_presenter_get_dirty_rect(presenter, &dirty, &rc);
    count = pr_presenter_get_dirty_rect_count(presenter);
    found_a = 0;
    found_b = 0;
    for (i = 0; i < count; ++i) {
        if (!pr_presenter_get_dirty_rect_at(presenter, i, &got)) {
            pr_presenter_destroy(presenter);
            return 304;
        }
        if (rect_equals(&got, 0, 0, 2, 2)) {
            found_a = 1;
        }
        if (rect_equals(&got, 6, 2, 2, 2)) {
            found_b = 1;
        }
    }
    pr_presenter_destroy(presenter);

    if (count != 2 || !found_a || !found_b) {
        return 305;
    }
    if (!rect_equals(&dirty, 0, 0, 8, 4)) {
        return 306;
    }
    if (pixel_at_buffer(dst, 8, 0, 0) != 0xFFFF0000u) {
        return 307;
    }
    if (pixel_at_buffer(dst, 8, 7, 3) != 0xFF00FF00u) {
        return 308;
    }
    if (pixel_at_buffer(dst, 8, 3, 1) != 0xFF0000FFu) {
        return 309;
    }

    return 0;
}

static int test_target_subrect_view(void)
{
    pr_u32 pixels[16];
    PR_TargetDesc target;
    PR_TargetDesc subtarget;
    PR_RectI rect;
    pr_u32 *subpixels;
    int i;

    for (i = 0; i < 16; ++i) {
        pixels[i] = 0u;
    }

    target.pixels = pixels;
    target.width = 4;
    target.height = 4;
    target.stride_bytes = 16;
    target.format = PR_PIXEL_ARGB8888;

    rect.x = 1;
    rect.y = 1;
    rect.w = 2;
    rect.h = 2;

    if (pr_target_desc_subrect(&target, &rect, &subtarget) != 0) {
        return 401;
    }
    if (subtarget.width != 2 || subtarget.height != 2 || subtarget.stride_bytes != 16) {
        return 402;
    }

    subpixels = (pr_u32 *)subtarget.pixels;
    subpixels[0] = 0xFFABCDEFu;
    if (pixels[5] != 0xFFABCDEFu) {
        return 403;
    }

    return 0;
}

int main(void)
{
    int rc;

    rc = test_compose_only_stage_frame();
    if (rc != 0) return rc;

    rc = test_command_buffer_subrect_blit();
    if (rc != 0) return rc;

    rc = test_multi_dirty_regions();
    if (rc != 0) return rc;

    rc = test_target_subrect_view();
    if (rc != 0) return rc;

    return 0;
}
