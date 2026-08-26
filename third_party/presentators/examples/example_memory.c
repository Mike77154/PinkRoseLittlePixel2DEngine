#include "../include/presentators/presentators.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void write_ppm(const char *path, const pr_u32 *pixels, int w, int h)
{
    FILE *fp;
    int x;
    int y;

    fp = fopen(path, "wb");
    if (!fp) {
        return;
    }

    fprintf(fp, "P6\n%d %d\n255\n", w, h);
    for (y = 0; y < h; ++y) {
        for (x = 0; x < w; ++x) {
            pr_u32 c;
            pr_u8 rgb[3];

            c = pixels[y * w + x];
            rgb[0] = (pr_u8)((c >> 16) & 0xFFu);
            rgb[1] = (pr_u8)((c >> 8) & 0xFFu);
            rgb[2] = (pr_u8)(c & 0xFFu);
            fwrite(rgb, 1u, 3u, fp);
        }
    }

    fclose(fp);
}

int main(void)
{
    enum { SRC_W = 160, SRC_H = 90, DST_W = 640, DST_H = 360 };
    pr_u32 *src;
    pr_u32 *dst;
    PR_NativeSurface surface;
    PR_PresenterDesc desc;
    PR_Presenter *presenter;
    PR_OutputPolicy policy;
    PR_FrameDesc frame;
    PR_Command commands[3];
    PR_CommandList list;
    int x;
    int y;
    int rc;

    src = (pr_u32 *)malloc((size_t)SRC_W * (size_t)SRC_H * sizeof(pr_u32));
    dst = (pr_u32 *)malloc((size_t)DST_W * (size_t)DST_H * sizeof(pr_u32));
    if (!src || !dst) {
        free(src);
        free(dst);
        return 1;
    }

    for (y = 0; y < SRC_H; ++y) {
        for (x = 0; x < SRC_W; ++x) {
            pr_u8 r;
            pr_u8 g;
            pr_u8 b;

            r = (pr_u8)((x * 255) / (SRC_W - 1));
            g = (pr_u8)((y * 255) / (SRC_H - 1));
            b = (pr_u8)(((x ^ y) * 255) / 255);
            src[y * SRC_W + x] = ((pr_u32)255u << 24) |
                                 ((pr_u32)r << 16) |
                                 ((pr_u32)g << 8) |
                                 (pr_u32)b;
        }
    }

    memset(&surface, 0, sizeof(surface));
    surface.platform = PR_PLATFORM_MEMORY;
    surface.handle.memory.pixels = dst;
    surface.handle.memory.width = DST_W;
    surface.handle.memory.height = DST_H;
    surface.handle.memory.stride_bytes = DST_W * 4;
    surface.handle.memory.format = PR_PIXEL_ARGB8888;

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_FIT;
    policy.filter_mode = PR_FILTER_BILINEAR;
    policy.clear_color = 0xFF101820u;

    memset(&desc, 0, sizeof(desc));
    desc.backend_kind = PR_BACKEND_MEMORY;
    desc.surface = surface;
    desc.output_width = DST_W;
    desc.output_height = DST_H;
    desc.policy = policy;

    presenter = 0;
    rc = pr_presenter_create(&presenter, &desc);
    if (rc != 0) {
        free(src);
        free(dst);
        return 2;
    }

    frame.pixels = src;
    frame.width = SRC_W;
    frame.height = SRC_H;
    frame.stride_bytes = SRC_W * 4;
    frame.format = PR_PIXEL_ARGB8888;

    memset(commands, 0, sizeof(commands));
    commands[0].kind = PR_CMD_FRAME_RECT;
    commands[0].u.frame_rect.x = pr_fixed_from_int(32);
    commands[0].u.frame_rect.y = pr_fixed_from_int(32);
    commands[0].u.frame_rect.w = pr_fixed_from_int(DST_W - 64);
    commands[0].u.frame_rect.h = pr_fixed_from_int(DST_H - 64);
    commands[0].u.frame_rect.thickness = pr_fixed_from_int(4);
    commands[0].u.frame_rect.color = 0xFFFFD166u;

    commands[1].kind = PR_CMD_LINE;
    commands[1].u.line.x0 = pr_fixed_from_int(0);
    commands[1].u.line.y0 = pr_fixed_from_int(0);
    commands[1].u.line.x1 = pr_fixed_from_int(DST_W - 1);
    commands[1].u.line.y1 = pr_fixed_from_int(DST_H - 1);
    commands[1].u.line.color = 0x80FFFFFFu;

    commands[2].kind = PR_CMD_FILL_RECT;
    commands[2].u.fill_rect.x = pr_fixed_from_int(48);
    commands[2].u.fill_rect.y = pr_fixed_from_int(DST_H - 64);
    commands[2].u.fill_rect.w = pr_fixed_from_int(180);
    commands[2].u.fill_rect.h = pr_fixed_from_int(24);
    commands[2].u.fill_rect.color = 0x80202020u;

    list.items = commands;
    list.count = 3;

    pr_presenter_present(presenter, &frame, &list);
    write_ppm("example_memory_output.ppm", dst, DST_W, DST_H);

    pr_presenter_destroy(presenter);
    free(src);
    free(dst);
    return 0;
}
