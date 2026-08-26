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

static void make_presenter(PR_Presenter **out_presenter,
                           pr_u32 *pixels,
                           int width,
                           int height)
{
    PR_PresenterDesc desc;
    PR_OutputPolicy policy;

    pr_output_policy_default(&policy);
    policy.scale_mode = PR_SCALE_FIT;
    policy.filter_mode = PR_FILTER_BILINEAR;
    policy.clear_color = 0xFF101820u;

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

    *out_presenter = (PR_Presenter *)0;
    pr_presenter_create(out_presenter, &desc);
}

int main(void)
{
    enum { SRC_W = 160, SRC_H = 120, DST_W = 640, DST_H = 360 };
    static const PR_Scene3DVertex cube_vertices[8] = {
        { { -65536, -65536, -65536 }, 0xFFFF4040u },
        { {  65536, -65536, -65536 }, 0xFF40FF40u },
        { {  65536,  65536, -65536 }, 0xFF4040FFu },
        { { -65536,  65536, -65536 }, 0xFFFFFF40u },
        { { -65536, -65536,  65536 }, 0xFFFF40FFu },
        { {  65536, -65536,  65536 }, 0xFF40FFFFu },
        { {  65536,  65536,  65536 }, 0xFFFFFFFFu },
        { { -65536,  65536,  65536 }, 0xFFFF8040u }
    };
    static const pr_u16 cube_indices[36] = {
        0, 2, 1, 0, 3, 2,
        4, 5, 6, 4, 6, 7,
        0, 1, 5, 0, 5, 4,
        2, 3, 7, 2, 7, 6,
        1, 2, 6, 1, 6, 5,
        0, 4, 7, 0, 7, 3
    };
    pr_u32 *scene_pixels;
    pr_u32 *output_pixels;
    pr_fixed *depth;
    PR_Scene3DTarget target;
    PR_Scene3DCamera camera;
    PR_Mat4Fx rot_y;
    PR_Mat4Fx rot_x;
    PR_Mat4Fx trans;
    PR_Mat4Fx tmp;
    PR_Mat4Fx model_view;
    PR_Presenter *presenter;
    PR_FrameDesc frame;
    PR_Command command;
    PR_CommandList list;
    int rc;

    scene_pixels = (pr_u32 *)malloc((size_t)SRC_W * (size_t)SRC_H * sizeof(pr_u32));
    output_pixels = (pr_u32 *)malloc((size_t)DST_W * (size_t)DST_H * sizeof(pr_u32));
    depth = (pr_fixed *)malloc((size_t)SRC_W * (size_t)SRC_H * sizeof(pr_fixed));
    if (!scene_pixels || !output_pixels || !depth) {
        free(scene_pixels);
        free(output_pixels);
        free(depth);
        return 1;
    }

    pr_scene3d_target_init(&target, scene_pixels, SRC_W, SRC_H, SRC_W * 4, depth, SRC_W);
    pr_scene3d_camera_default(&camera, SRC_W, SRC_H);
    camera.focal_length = pr_fixed_from_int(90);
    camera.far_z = pr_fixed_from_int(32);

    pr_scene3d_clear_color(&target, 0xFF0B1020u);
    pr_scene3d_clear_depth(&target, camera.far_z);

    pr_scene3d_mat_rotate_y(&rot_y, pr_fixed_from_ratio(1, 10));
    pr_scene3d_mat_rotate_x(&rot_x, pr_fixed_from_ratio(1, 18));
    pr_scene3d_mat_translate(&trans, 0, 0, pr_fixed_from_int(4));
    pr_scene3d_mat_mul(&tmp, &rot_y, &rot_x);
    pr_scene3d_mat_mul(&model_view, &trans, &tmp);

    rc = pr_scene3d_draw_indexed(&target,
                                 &model_view,
                                 &camera,
                                 cube_vertices,
                                 8,
                                 cube_indices,
                                 36,
                                 PR_SCENE3D_DEFAULT | PR_SCENE3D_WIREFRAME);
    if (rc != PR_OK) {
        free(scene_pixels);
        free(output_pixels);
        free(depth);
        return 2;
    }

    make_presenter(&presenter, output_pixels, DST_W, DST_H);
    if (!presenter) {
        free(scene_pixels);
        free(output_pixels);
        free(depth);
        return 3;
    }

    frame.pixels = scene_pixels;
    frame.width = SRC_W;
    frame.height = SRC_H;
    frame.stride_bytes = SRC_W * 4;
    frame.format = PR_PIXEL_ARGB8888;

    memset(&command, 0, sizeof(command));
    command.kind = PR_CMD_FRAME_RECT;
    command.u.frame_rect.x = pr_fixed_from_int(16);
    command.u.frame_rect.y = pr_fixed_from_int(16);
    command.u.frame_rect.w = pr_fixed_from_int(DST_W - 32);
    command.u.frame_rect.h = pr_fixed_from_int(DST_H - 32);
    command.u.frame_rect.thickness = pr_fixed_from_int(3);
    command.u.frame_rect.color = 0xFF50D890u;
    list.items = &command;
    list.count = 1;

    rc = pr_presenter_present(presenter, &frame, &list);
    pr_presenter_destroy(presenter);
    if (rc != PR_OK) {
        free(scene_pixels);
        free(output_pixels);
        free(depth);
        return 4;
    }

    write_ppm("example_scene3d.ppm", output_pixels, DST_W, DST_H);
    free(scene_pixels);
    free(output_pixels);
    free(depth);
    return 0;
}
