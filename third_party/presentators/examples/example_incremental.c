#include "../include/presentators/presentators.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    pr_u32 output[64];
    pr_u32 atlas[16];
    PR_OutputPolicy policy;
    PR_PresenterDesc desc;
    PR_Presenter *presenter;
    PR_FrameDesc atlas_frame;
    PR_CommandBuffer buffer;
    PR_CommandList list;
    PR_RectI subrect;
    PR_Command base_clear;
    PR_CommandList base_list;
    PR_RectI dirty;
    int dirty_valid;
    int dirty_count;
    int rc;
    int i;

    memset(output, 0, sizeof(output));

    atlas[0] = 0xFFFF0000u; atlas[1] = 0xFFFF0000u; atlas[2] = 0xFF00FF00u; atlas[3] = 0xFF00FF00u;
    atlas[4] = 0xFFFF0000u; atlas[5] = 0xFFFF0000u; atlas[6] = 0xFF00FF00u; atlas[7] = 0xFF00FF00u;
    atlas[8] = 0xFF0000FFu; atlas[9] = 0xFF0000FFu; atlas[10] = 0xFFFFFF00u; atlas[11] = 0xFFFFFF00u;
    atlas[12] = 0xFF0000FFu; atlas[13] = 0xFF0000FFu; atlas[14] = 0xFFFFFF00u; atlas[15] = 0xFFFFFF00u;

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_STRETCH;
    policy.filter_mode = PR_FILTER_NEAREST;

    memset(&desc, 0, sizeof(desc));
    desc.backend_kind = PR_BACKEND_MEMORY;
    desc.surface.platform = PR_PLATFORM_MEMORY;
    desc.surface.handle.memory.pixels = output;
    desc.surface.handle.memory.width = 8;
    desc.surface.handle.memory.height = 8;
    desc.surface.handle.memory.stride_bytes = 32;
    desc.surface.handle.memory.format = PR_PIXEL_ARGB8888;
    desc.output_width = 8;
    desc.output_height = 8;
    desc.policy = policy;

    presenter = (PR_Presenter *)0;
    rc = pr_presenter_create(&presenter, &desc);
    if (rc != PR_OK) {
        printf("presenter_create failed: %s\n", pr_result_string(rc));
        return 1;
    }

    atlas_frame.pixels = atlas;
    atlas_frame.width = 4;
    atlas_frame.height = 4;
    atlas_frame.stride_bytes = 16;
    atlas_frame.format = PR_PIXEL_ARGB8888;

    memset(&base_clear, 0, sizeof(base_clear));
    base_clear.kind = PR_CMD_CLEAR;
    base_clear.u.clear.color = 0xFF202020u;
    base_list.items = &base_clear;
    base_list.count = 1;
    rc = pr_presenter_present(presenter, (const PR_FrameDesc *)0, &base_list);
    if (rc != PR_OK) {
        printf("base clear failed: %s\n", pr_result_string(rc));
        pr_presenter_destroy(presenter);
        return 2;
    }

    pr_command_buffer_init(&buffer);

    subrect.x = 0;
    subrect.y = 0;
    subrect.w = 2;
    subrect.h = 2;
    rc = pr_command_buffer_push_blit_subrect(&buffer,
                                             &atlas_frame,
                                             &subrect,
                                             0,
                                             0,
                                             pr_fixed_from_int(2),
                                             pr_fixed_from_int(2),
                                             0xFFFFFFFFu,
                                             PR_FILTER_NEAREST);
    if (rc != PR_OK) {
        printf("push blit 0 failed: %s\n", pr_result_string(rc));
        pr_command_buffer_destroy(&buffer);
        pr_presenter_destroy(presenter);
        return 3;
    }

    subrect.x = 2;
    subrect.y = 2;
    subrect.w = 2;
    subrect.h = 2;
    rc = pr_command_buffer_push_blit_subrect(&buffer,
                                             &atlas_frame,
                                             &subrect,
                                             pr_fixed_from_int(6),
                                             pr_fixed_from_int(6),
                                             pr_fixed_from_int(2),
                                             pr_fixed_from_int(2),
                                             0xFFFFFFFFu,
                                             PR_FILTER_NEAREST);
    if (rc != PR_OK) {
        printf("push blit 1 failed: %s\n", pr_result_string(rc));
        pr_command_buffer_destroy(&buffer);
        pr_presenter_destroy(presenter);
        return 4;
    }

    pr_command_buffer_to_list(&buffer, &list);
    rc = pr_presenter_present_ex(presenter,
                                 (const PR_FrameDesc *)0,
                                 &list,
                                 PR_PRESENT_KEEP_STAGE);
    if (rc != PR_OK) {
        printf("incremental present failed: %s\n", pr_result_string(rc));
        pr_command_buffer_destroy(&buffer);
        pr_presenter_destroy(presenter);
        return 5;
    }

    dirty_valid = 0;
    memset(&dirty, 0, sizeof(dirty));
    pr_presenter_get_dirty_rect(presenter, &dirty, &dirty_valid);
    dirty_count = pr_presenter_get_dirty_rect_count(presenter);
    printf("dirty regions: %d\n", dirty_count);
    if (dirty_valid) {
        printf("dirty union: x=%d y=%d w=%d h=%d\n", dirty.x, dirty.y, dirty.w, dirty.h);
        for (i = 0; i < dirty_count; ++i) {
            if (pr_presenter_get_dirty_rect_at(presenter, i, &dirty)) {
                printf("  region[%d] = x=%d y=%d w=%d h=%d\n", i, dirty.x, dirty.y, dirty.w, dirty.h);
            }
        }
    }
    printf("top-left pixel: 0x%08X\n", output[0]);
    printf("bottom-right pixel: 0x%08X\n", output[63]);

    pr_command_buffer_destroy(&buffer);
    pr_presenter_destroy(presenter);
    return 0;
}
