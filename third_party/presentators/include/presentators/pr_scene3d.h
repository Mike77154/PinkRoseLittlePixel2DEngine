#ifndef PR_SCENE3D_H
#define PR_SCENE3D_H

#include "pr_fixed.h"
#include "pr_surface.h"

PR_EXTERN_C_BEGIN

typedef struct PR_Vec3Fx {
    pr_fixed x;
    pr_fixed y;
    pr_fixed z;
} PR_Vec3Fx;

typedef struct PR_Vec4Fx {
    pr_fixed x;
    pr_fixed y;
    pr_fixed z;
    pr_fixed w;
} PR_Vec4Fx;

typedef struct PR_Mat4Fx {
    pr_fixed m[16];
} PR_Mat4Fx;

typedef struct PR_Scene3DVertex {
    PR_Vec3Fx position;
    pr_u32 color;
} PR_Scene3DVertex;

typedef struct PR_Scene3DCamera {
    pr_fixed focal_length;
    pr_fixed near_z;
    pr_fixed far_z;
} PR_Scene3DCamera;

typedef struct PR_Scene3DTarget {
    PR_TargetDesc color;
    pr_fixed *depth;
    int depth_stride;
} PR_Scene3DTarget;

typedef enum PR_Scene3DFlags {
    PR_SCENE3D_CULL_BACK   = 1,
    PR_SCENE3D_WIREFRAME   = 2,
    PR_SCENE3D_DEPTH_TEST  = 4,
    PR_SCENE3D_DEPTH_WRITE = 8,
    PR_SCENE3D_DEFAULT     = 13
} PR_Scene3DFlags;

void pr_scene3d_target_init(PR_Scene3DTarget *out_target,
                            void *pixels,
                            int width,
                            int height,
                            int stride_bytes,
                            pr_fixed *depth,
                            int depth_stride);
void pr_scene3d_camera_default(PR_Scene3DCamera *out_camera,
                               int target_width,
                               int target_height);
void pr_scene3d_clear_color(PR_Scene3DTarget *target, pr_u32 color);
void pr_scene3d_clear_depth(PR_Scene3DTarget *target, pr_fixed depth_value);

void pr_scene3d_mat_identity(PR_Mat4Fx *out_mat);
void pr_scene3d_mat_mul(PR_Mat4Fx *out_mat,
                        const PR_Mat4Fx *a,
                        const PR_Mat4Fx *b);
void pr_scene3d_mat_translate(PR_Mat4Fx *out_mat,
                              pr_fixed tx,
                              pr_fixed ty,
                              pr_fixed tz);
void pr_scene3d_mat_scale(PR_Mat4Fx *out_mat,
                          pr_fixed sx,
                          pr_fixed sy,
                          pr_fixed sz);
void pr_scene3d_mat_rotate_x(PR_Mat4Fx *out_mat, pr_fixed turns);
void pr_scene3d_mat_rotate_y(PR_Mat4Fx *out_mat, pr_fixed turns);
void pr_scene3d_mat_rotate_z(PR_Mat4Fx *out_mat, pr_fixed turns);

int pr_scene3d_draw_indexed(PR_Scene3DTarget *target,
                            const PR_Mat4Fx *model_view,
                            const PR_Scene3DCamera *camera,
                            const PR_Scene3DVertex *vertices,
                            int vertex_count,
                            const pr_u16 *indices,
                            int index_count,
                            unsigned int flags);

PR_EXTERN_C_END

#endif
