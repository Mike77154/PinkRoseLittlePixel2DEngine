#include "../include/presentators/presentators.h"

#include <string.h>

static int argb_approx(pr_u32 actual, pr_u32 expected, int tolerance)
{
    int da;
    int dr;
    int dg;
    int db;

    da = (int)((actual >> 24) & 0xFFu) - (int)((expected >> 24) & 0xFFu);
    dr = (int)((actual >> 16) & 0xFFu) - (int)((expected >> 16) & 0xFFu);
    dg = (int)((actual >> 8) & 0xFFu) - (int)((expected >> 8) & 0xFFu);
    db = (int)(actual & 0xFFu) - (int)(expected & 0xFFu);

    if (da < 0) da = -da;
    if (dr < 0) dr = -dr;
    if (dg < 0) dg = -dg;
    if (db < 0) db = -db;

    return da <= tolerance && dr <= tolerance && dg <= tolerance && db <= tolerance;
}

int main(void)
{
    enum { W = 64, H = 64 };
    pr_u32 color[W * H];
    pr_fixed depth[W * H];
    PR_Scene3DTarget target;
    PR_Scene3DCamera camera;
    PR_Mat4Fx identity;
    PR_Scene3DVertex vertices[6];
    pr_u16 indices[6];
    int rc;

    memset(color, 0, sizeof(color));
    pr_scene3d_target_init(&target, color, W, H, W * 4, depth, W);
    pr_scene3d_camera_default(&camera, W, H);
    camera.focal_length = pr_fixed_from_int(48);
    camera.near_z = pr_fixed_from_ratio(1, 10);
    camera.far_z = pr_fixed_from_int(16);

    pr_scene3d_clear_color(&target, 0xFF000000u);
    pr_scene3d_clear_depth(&target, camera.far_z);
    pr_scene3d_mat_identity(&identity);

    vertices[0].position.x = pr_fixed_from_ratio(-1, 2);
    vertices[0].position.y = pr_fixed_from_ratio(-1, 2);
    vertices[0].position.z = pr_fixed_from_int(2);
    vertices[0].color = 0xFFFF0000u;
    vertices[1].position.x = pr_fixed_from_ratio(1, 2);
    vertices[1].position.y = pr_fixed_from_ratio(-1, 2);
    vertices[1].position.z = pr_fixed_from_int(2);
    vertices[1].color = 0xFFFF0000u;
    vertices[2].position.x = 0;
    vertices[2].position.y = pr_fixed_from_ratio(1, 2);
    vertices[2].position.z = pr_fixed_from_int(2);
    vertices[2].color = 0xFFFF0000u;

    vertices[3].position.x = pr_fixed_from_ratio(-1, 2);
    vertices[3].position.y = pr_fixed_from_ratio(-1, 2);
    vertices[3].position.z = pr_fixed_from_int(4);
    vertices[3].color = 0xFF0000FFu;
    vertices[4].position.x = pr_fixed_from_ratio(1, 2);
    vertices[4].position.y = pr_fixed_from_ratio(-1, 2);
    vertices[4].position.z = pr_fixed_from_int(4);
    vertices[4].color = 0xFF0000FFu;
    vertices[5].position.x = 0;
    vertices[5].position.y = pr_fixed_from_ratio(1, 2);
    vertices[5].position.z = pr_fixed_from_int(4);
    vertices[5].color = 0xFF0000FFu;

    indices[0] = 0;
    indices[1] = 2;
    indices[2] = 1;
    indices[3] = 3;
    indices[4] = 5;
    indices[5] = 4;

    rc = pr_scene3d_draw_indexed(&target,
                                 &identity,
                                 &camera,
                                 vertices,
                                 6,
                                 indices,
                                 6,
                                 PR_SCENE3D_DEPTH_TEST | PR_SCENE3D_DEPTH_WRITE);
    if (rc != PR_OK) {
        return 101;
    }

    if (!argb_approx(color[(H / 2) * W + (W / 2)], 0xFFFF0000u, 8)) {
        return 102;
    }
    if (color[0] != 0xFF000000u) {
        return 103;
    }

    return 0;
}
