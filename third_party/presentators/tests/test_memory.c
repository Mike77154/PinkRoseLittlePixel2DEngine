#include "../include/presentators/presentators.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int rgb_eq(pr_u32 a, pr_u32 b)
{
    return (a & 0x00FFFFFFu) == (b & 0x00FFFFFFu);
}

static int argb_approx(pr_u32 a, pr_u32 b, int tolerance)
{
    int da;
    int dr;
    int dg;
    int db;

    da = (int)((a >> 24) & 0xFFu) - (int)((b >> 24) & 0xFFu);
    dr = (int)((a >> 16) & 0xFFu) - (int)((b >> 16) & 0xFFu);
    dg = (int)((a >> 8) & 0xFFu) - (int)((b >> 8) & 0xFFu);
    db = (int)(a & 0xFFu) - (int)(b & 0xFFu);

    if (da < 0) da = -da;
    if (dr < 0) dr = -dr;
    if (dg < 0) dg = -dg;
    if (db < 0) db = -db;

    return da <= tolerance && dr <= tolerance && dg <= tolerance && db <= tolerance;
}

static pr_u32 pixel_at(const pr_u32 *pixels, int width, int x, int y)
{
    return pixels[(y * width) + x];
}

static int create_memory_presenter(PR_Presenter **out_presenter,
                                   void *pixels,
                                   int width,
                                   int height,
                                   int stride_bytes,
                                   PR_PixelFormat format,
                                   const PR_OutputPolicy *policy)
{
    PR_NativeSurface surface;
    PR_PresenterDesc desc;

    memset(&surface, 0, sizeof(surface));
    memset(&desc, 0, sizeof(desc));

    surface.platform = PR_PLATFORM_MEMORY;
    surface.handle.memory.pixels = pixels;
    surface.handle.memory.width = width;
    surface.handle.memory.height = height;
    surface.handle.memory.stride_bytes = stride_bytes;
    surface.handle.memory.format = format;

    desc.backend_kind = PR_BACKEND_MEMORY;
    desc.surface = surface;
    desc.output_width = width;
    desc.output_height = height;
    desc.policy = *policy;

    return pr_presenter_create(out_presenter, &desc);
}

static int present_frame(PR_Presenter *presenter,
                         const void *pixels,
                         int width,
                         int height,
                         int stride_bytes,
                         PR_PixelFormat format,
                         const PR_CommandList *commands)
{
    PR_FrameDesc frame;

    frame.pixels = pixels;
    frame.width = width;
    frame.height = height;
    frame.stride_bytes = stride_bytes;
    frame.format = format;

    return pr_presenter_present(presenter, &frame, commands);
}

static int test_stretch_nearest(void)
{
    pr_u32 src[4];
    pr_u32 dst[16];
    PR_Presenter *presenter;
    PR_OutputPolicy policy;
    int rc;

    src[0] = 0xFFFF0000u;
    src[1] = 0xFF00FF00u;
    src[2] = 0xFF0000FFu;
    src[3] = 0xFFFFFFFFu;
    memset(dst, 0, sizeof(dst));

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_STRETCH;
    policy.filter_mode = PR_FILTER_NEAREST;

    presenter = 0;
    rc = create_memory_presenter(&presenter, dst, 4, 4, 16, PR_PIXEL_ARGB8888, &policy);
    if (rc != 0) {
        return 101;
    }

    rc = present_frame(presenter, src, 2, 2, 8, PR_PIXEL_ARGB8888, (const PR_CommandList *)0);
    pr_presenter_destroy(presenter);
    if (rc != 0) {
        return 102;
    }

    if (!rgb_eq(dst[0], src[0])) return 103;
    if (!rgb_eq(dst[3], src[1])) return 104;
    if (!rgb_eq(dst[12], src[2])) return 105;
    if (!rgb_eq(dst[15], src[3])) return 106;

    return 0;
}

static int test_fit_letterbox(void)
{
    pr_u32 src[2];
    pr_u32 dst[16];
    PR_Presenter *presenter;
    PR_OutputPolicy policy;
    int rc;

    src[0] = 0xFFFF0000u;
    src[1] = 0xFF00FF00u;
    memset(dst, 0, sizeof(dst));

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_FIT;
    policy.filter_mode = PR_FILTER_NEAREST;
    policy.clear_color = 0xFF102030u;

    presenter = 0;
    rc = create_memory_presenter(&presenter, dst, 4, 4, 16, PR_PIXEL_ARGB8888, &policy);
    if (rc != 0) {
        return 201;
    }

    rc = present_frame(presenter, src, 2, 1, 8, PR_PIXEL_ARGB8888, (const PR_CommandList *)0);
    pr_presenter_destroy(presenter);
    if (rc != 0) {
        return 202;
    }

    if (pixel_at(dst, 4, 0, 0) != 0xFF102030u) return 203;
    if (pixel_at(dst, 4, 3, 0) != 0xFF102030u) return 204;
    if (!rgb_eq(pixel_at(dst, 4, 0, 1), 0xFFFF0000u)) return 205;
    if (!rgb_eq(pixel_at(dst, 4, 3, 1), 0xFF00FF00u)) return 206;
    if (!rgb_eq(pixel_at(dst, 4, 0, 2), 0xFFFF0000u)) return 207;
    if (!rgb_eq(pixel_at(dst, 4, 3, 2), 0xFF00FF00u)) return 208;
    if (pixel_at(dst, 4, 0, 3) != 0xFF102030u) return 209;
    if (pixel_at(dst, 4, 3, 3) != 0xFF102030u) return 210;

    return 0;
}

static int test_rotation_clockwise(void)
{
    pr_u32 src[6];
    pr_u32 dst[6];
    PR_Presenter *presenter;
    PR_OutputPolicy policy;
    int rc;

    src[0] = 0xFF110000u;
    src[1] = 0xFF220000u;
    src[2] = 0xFF330000u;
    src[3] = 0xFF440000u;
    src[4] = 0xFF550000u;
    src[5] = 0xFF660000u;
    memset(dst, 0, sizeof(dst));

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_FIT;
    policy.filter_mode = PR_FILTER_NEAREST;
    policy.rotation_quadrants = 1;

    presenter = 0;
    rc = create_memory_presenter(&presenter, dst, 3, 2, 12, PR_PIXEL_ARGB8888, &policy);
    if (rc != 0) {
        return 301;
    }

    rc = present_frame(presenter, src, 2, 3, 8, PR_PIXEL_ARGB8888, (const PR_CommandList *)0);
    pr_presenter_destroy(presenter);
    if (rc != 0) {
        return 302;
    }

    if (dst[0] != src[4]) return 303;
    if (dst[1] != src[2]) return 304;
    if (dst[2] != src[0]) return 305;
    if (dst[3] != src[5]) return 306;
    if (dst[4] != src[3]) return 307;
    if (dst[5] != src[1]) return 308;

    return 0;
}

static int test_flip_xy(void)
{
    pr_u32 src[4];
    pr_u32 dst[4];
    PR_Presenter *presenter;
    PR_OutputPolicy policy;
    int rc;

    src[0] = 0xFFFF0000u;
    src[1] = 0xFF00FF00u;
    src[2] = 0xFF0000FFu;
    src[3] = 0xFFFFFFFFu;
    memset(dst, 0, sizeof(dst));

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_STRETCH;
    policy.filter_mode = PR_FILTER_NEAREST;
    policy.flip_x = 1;
    policy.flip_y = 1;

    presenter = 0;
    rc = create_memory_presenter(&presenter, dst, 2, 2, 8, PR_PIXEL_ARGB8888, &policy);
    if (rc != 0) {
        return 401;
    }

    rc = present_frame(presenter, src, 2, 2, 8, PR_PIXEL_ARGB8888, (const PR_CommandList *)0);
    pr_presenter_destroy(presenter);
    if (rc != 0) {
        return 402;
    }

    if (!rgb_eq(dst[0], 0xFFFFFFFFu)) return 403;
    if (!rgb_eq(dst[1], 0xFF0000FFu)) return 404;
    if (!rgb_eq(dst[2], 0xFF00FF00u)) return 405;
    if (!rgb_eq(dst[3], 0xFFFF0000u)) return 406;

    return 0;
}

static int test_bilinear_alpha_sampling(void)
{
    pr_u32 src[2];
    pr_u32 dst[3];
    PR_Presenter *presenter;
    PR_OutputPolicy policy;
    int rc;

    src[0] = 0x00000000u;
    src[1] = 0xFFFFFFFFu;
    memset(dst, 0, sizeof(dst));

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_STRETCH;
    policy.filter_mode = PR_FILTER_BILINEAR;
    policy.clear_color = 0xFF000000u;
    policy.allow_source_alpha = 1;

    presenter = 0;
    rc = create_memory_presenter(&presenter, dst, 3, 1, 12, PR_PIXEL_ARGB8888, &policy);
    if (rc != 0) {
        return 501;
    }

    rc = present_frame(presenter, src, 2, 1, 8, PR_PIXEL_ARGB8888, (const PR_CommandList *)0);
    pr_presenter_destroy(presenter);
    if (rc != 0) {
        return 502;
    }

    if (!argb_approx(dst[0], 0xFF000000u, 2)) return 503;
    if (!argb_approx(dst[1], 0xFF808080u, 6)) return 504;
    if (!argb_approx(dst[2], 0xFFFFFFFFu, 2)) return 505;

    return 0;
}

static int test_commands(void)
{
    pr_u32 src[16];
    pr_u32 dst[16];
    PR_Presenter *presenter;
    PR_OutputPolicy policy;
    PR_Command commands[3];
    PR_CommandList list;
    int rc;

    memset(src, 0, sizeof(src));
    memset(dst, 0, sizeof(dst));
    memset(commands, 0, sizeof(commands));

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_STRETCH;
    policy.filter_mode = PR_FILTER_NEAREST;

    commands[0].kind = PR_CMD_FILL_RECT;
    commands[0].u.fill_rect.x = pr_fixed_from_int(1);
    commands[0].u.fill_rect.y = pr_fixed_from_int(1);
    commands[0].u.fill_rect.w = pr_fixed_from_int(2);
    commands[0].u.fill_rect.h = pr_fixed_from_int(2);
    commands[0].u.fill_rect.color = 0x80FF0000u;

    commands[1].kind = PR_CMD_LINE;
    commands[1].u.line.x0 = pr_fixed_from_int(0);
    commands[1].u.line.y0 = pr_fixed_from_int(0);
    commands[1].u.line.x1 = pr_fixed_from_int(3);
    commands[1].u.line.y1 = pr_fixed_from_int(3);
    commands[1].u.line.color = 0xFFFFFFFFu;

    commands[2].kind = PR_CMD_FRAME_RECT;
    commands[2].u.frame_rect.x = pr_fixed_from_int(0);
    commands[2].u.frame_rect.y = pr_fixed_from_int(0);
    commands[2].u.frame_rect.w = pr_fixed_from_int(4);
    commands[2].u.frame_rect.h = pr_fixed_from_int(4);
    commands[2].u.frame_rect.thickness = pr_fixed_from_int(1);
    commands[2].u.frame_rect.color = 0xFF00FF00u;

    list.items = commands;
    list.count = 3;

    presenter = 0;
    rc = create_memory_presenter(&presenter, dst, 4, 4, 16, PR_PIXEL_ARGB8888, &policy);
    if (rc != 0) {
        return 601;
    }

    rc = present_frame(presenter, src, 4, 4, 16, PR_PIXEL_ARGB8888, &list);
    pr_presenter_destroy(presenter);
    if (rc != 0) {
        return 602;
    }

    if (!argb_approx(pixel_at(dst, 4, 1, 0), 0xFF00FF00u, 1)) return 603;
    if (!argb_approx(pixel_at(dst, 4, 1, 1), 0xFFFFFFFFu, 1)) return 604;
    if (!argb_approx(pixel_at(dst, 4, 2, 1), 0xFF800000u, 6)) return 605;

    return 0;
}

static int test_blit_a8_modulate(void)
{
    pr_u32 src[16];
    pr_u32 dst[16];
    pr_u8 mask[1];
    PR_Presenter *presenter;
    PR_OutputPolicy policy;
    PR_Command command;
    PR_CommandList list;
    int rc;

    memset(src, 0, sizeof(src));
    memset(dst, 0, sizeof(dst));
    memset(&command, 0, sizeof(command));
    mask[0] = 128u;

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_STRETCH;
    policy.filter_mode = PR_FILTER_NEAREST;

    command.kind = PR_CMD_BLIT;
    command.u.blit.source.pixels = mask;
    command.u.blit.source.width = 1;
    command.u.blit.source.height = 1;
    command.u.blit.source.stride_bytes = 1;
    command.u.blit.source.format = PR_PIXEL_A8;
    command.u.blit.x = pr_fixed_from_int(1);
    command.u.blit.y = pr_fixed_from_int(1);
    command.u.blit.w = pr_fixed_from_int(2);
    command.u.blit.h = pr_fixed_from_int(2);
    command.u.blit.modulate = 0xFFFF0000u;
    command.u.blit.filter_mode = PR_FILTER_NEAREST;

    list.items = &command;
    list.count = 1;

    presenter = 0;
    rc = create_memory_presenter(&presenter, dst, 4, 4, 16, PR_PIXEL_ARGB8888, &policy);
    if (rc != 0) {
        return 701;
    }

    rc = present_frame(presenter, src, 4, 4, 16, PR_PIXEL_ARGB8888, &list);
    pr_presenter_destroy(presenter);
    if (rc != 0) {
        return 702;
    }

    if (!argb_approx(pixel_at(dst, 4, 1, 1), 0xFF800000u, 6)) return 703;
    if (!argb_approx(pixel_at(dst, 4, 2, 2), 0xFF800000u, 6)) return 704;

    return 0;
}

static int test_format_conversions(void)
{
    pr_u16 src565[2];
    pr_u32 dst32[2];
    pr_u32 src32[2];
    pr_u16 dst565[2];
    PR_Presenter *presenter;
    PR_OutputPolicy policy;
    int rc;

    src565[0] = 0xF800u;
    src565[1] = 0x07E0u;
    memset(dst32, 0, sizeof(dst32));

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_STRETCH;
    policy.filter_mode = PR_FILTER_NEAREST;

    presenter = 0;
    rc = create_memory_presenter(&presenter, dst32, 2, 1, 8, PR_PIXEL_ARGB8888, &policy);
    if (rc != 0) {
        return 801;
    }

    rc = present_frame(presenter, src565, 2, 1, 4, PR_PIXEL_RGB565, (const PR_CommandList *)0);
    pr_presenter_destroy(presenter);
    if (rc != 0) {
        return 802;
    }

    if (!rgb_eq(dst32[0], 0xFFFF0000u)) return 803;
    if (!rgb_eq(dst32[1], 0xFF00FF00u)) return 804;

    src32[0] = 0xFFFF0000u;
    src32[1] = 0xFF00FF00u;
    dst565[0] = 0u;
    dst565[1] = 0u;

    presenter = 0;
    rc = create_memory_presenter(&presenter, dst565, 2, 1, 4, PR_PIXEL_RGB565, &policy);
    if (rc != 0) {
        return 805;
    }

    rc = present_frame(presenter, src32, 2, 1, 8, PR_PIXEL_ARGB8888, (const PR_CommandList *)0);
    pr_presenter_destroy(presenter);
    if (rc != 0) {
        return 806;
    }

    if (dst565[0] != 0xF800u) return 807;
    if (dst565[1] != 0x07E0u) return 808;

    return 0;
}

static int test_invalid_args_and_contracts(void)
{
    PR_PresenterDesc desc;
    PR_OutputPolicy policy;
    PR_Presenter *presenter;
    pr_u32 pixels32[16];
    PR_FrameDesc frame;
    int rc;

    memset(pixels32, 0, sizeof(pixels32));
    memset(&desc, 0, sizeof(desc));
    pr_output_policy_default(&policy);

    desc.backend_kind = PR_BACKEND_MEMORY;
    desc.surface.platform = PR_PLATFORM_MEMORY;
    desc.surface.handle.memory.pixels = pixels32;
    desc.surface.handle.memory.width = 4;
    desc.surface.handle.memory.height = 4;
    desc.surface.handle.memory.stride_bytes = 16;
    desc.surface.handle.memory.format = PR_PIXEL_ARGB8888;
    desc.output_width = 8;
    desc.output_height = 8;
    desc.policy = policy;
    presenter = 0;
    if (pr_presenter_create(&presenter, &desc) == 0) {
        pr_presenter_destroy(presenter);
        return 901;
    }

    desc.output_width = 4;
    desc.output_height = 4;
    desc.surface.handle.memory.stride_bytes = 4;
    presenter = 0;
    if (pr_presenter_create(&presenter, &desc) == 0) {
        pr_presenter_destroy(presenter);
        return 902;
    }

    memset(&desc, 0, sizeof(desc));
    desc.backend_kind = PR_BACKEND_NULL;
    desc.surface.platform = PR_PLATFORM_NONE;
    desc.output_width = 2;
    desc.output_height = 2;
    desc.policy = policy;
    presenter = 0;
    rc = pr_presenter_create(&presenter, &desc);
    if (rc != 0 || !presenter) {
        return 903;
    }

    frame.pixels = pixels32;
    frame.width = 1;
    frame.height = 1;
    frame.stride_bytes = 4;
    frame.format = PR_PIXEL_ARGB8888;
    rc = pr_presenter_present(presenter, &frame, (const PR_CommandList *)0);
    pr_presenter_destroy(presenter);
    if (rc != 0) {
        return 904;
    }

    pr_output_policy_default(&policy);
    presenter = 0;
    rc = create_memory_presenter(&presenter, pixels32, 4, 4, 16, PR_PIXEL_ARGB8888, &policy);
    if (rc != 0) {
        return 905;
    }
    rc = pr_presenter_resize(presenter, 8, 8);
    pr_presenter_destroy(presenter);
    if (rc == 0) {
        return 906;
    }

    return 0;
}

static int test_policy_and_fixed(void)
{
    pr_u32 pixels[4];
    PR_Presenter *presenter;
    PR_OutputPolicy policy;
    PR_OutputPolicy read_back;
    int rc;

    memset(pixels, 0, sizeof(pixels));
    pr_output_policy_default(&policy);

    presenter = 0;
    rc = create_memory_presenter(&presenter, pixels, 2, 2, 8, PR_PIXEL_ARGB8888, &policy);
    if (rc != 0) {
        return 1001;
    }

    memset(&policy, 0, sizeof(policy));
    policy.scale_mode = (PR_ScaleMode)99;
    policy.filter_mode = (PR_FilterMode)99;
    policy.clear_color = 0x00112233u;
    policy.rotation_quadrants = 5;
    policy.flip_x = -3;
    policy.flip_y = 2;
    policy.allow_source_alpha = -1;

    rc = pr_presenter_set_policy(presenter, &policy);
    if (rc != 0) {
        pr_presenter_destroy(presenter);
        return 1002;
    }

    memset(&read_back, 0, sizeof(read_back));
    pr_presenter_get_policy(presenter, &read_back);
    pr_presenter_destroy(presenter);

    if (read_back.scale_mode != PR_SCALE_FIT) return 1003;
    if (read_back.filter_mode != PR_FILTER_NEAREST) return 1004;
    if (read_back.clear_color != 0x00112233u) return 1005;
    if (read_back.rotation_quadrants != 1) return 1006;
    if (read_back.flip_x != 1) return 1007;
    if (read_back.flip_y != 1) return 1008;
    if (read_back.allow_source_alpha != 1) return 1009;

    if (pr_fixed_from_int(40000) != (pr_fixed)INT_MAX) return 1010;
    if (pr_fixed_from_int(-40000) != (pr_fixed)INT_MIN) return 1011;
    if (pr_fixed_mul(pr_fixed_from_int(30000), pr_fixed_from_int(2)) != (pr_fixed)INT_MAX) return 1012;
    if (pr_fixed_mul_int(pr_fixed_from_int(-30000), 2) != (pr_fixed)INT_MIN) return 1013;
    if (pr_fixed_from_ratio(-40000, 1) != (pr_fixed)INT_MIN) return 1014;

    return 0;
}

int main(void)
{
    int rc;

    rc = test_stretch_nearest();
    if (rc != 0) return rc;

    rc = test_fit_letterbox();
    if (rc != 0) return rc;

    rc = test_rotation_clockwise();
    if (rc != 0) return rc;

    rc = test_flip_xy();
    if (rc != 0) return rc;

    rc = test_bilinear_alpha_sampling();
    if (rc != 0) return rc;

    rc = test_commands();
    if (rc != 0) return rc;

    rc = test_blit_a8_modulate();
    if (rc != 0) return rc;

    rc = test_format_conversions();
    if (rc != 0) return rc;

    rc = test_invalid_args_and_contracts();
    if (rc != 0) return rc;

    rc = test_policy_and_fixed();
    if (rc != 0) return rc;

    return 0;
}
