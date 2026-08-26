#include "../include/presentators/pr_scene3d.h"
#include "../include/presentators/pr_presenter.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

typedef struct PR_Scene3DProjectedVertex {
    int x;
    int y;
    pr_fixed z;
    pr_u32 color;
    int valid;
} PR_Scene3DProjectedVertex;

static pr_u32 pr_scene3d_pack_argb(pr_u8 a, pr_u8 r, pr_u8 g, pr_u8 b)
{
    return (((pr_u32)a) << 24) |
           (((pr_u32)r) << 16) |
           (((pr_u32)g) << 8) |
           ((pr_u32)b);
}

static pr_u8 pr_scene3d_color_a(pr_u32 color)
{
    return (pr_u8)((color >> 24) & 0xFFu);
}

static pr_u8 pr_scene3d_color_r(pr_u32 color)
{
    return (pr_u8)((color >> 16) & 0xFFu);
}

static pr_u8 pr_scene3d_color_g(pr_u32 color)
{
    return (pr_u8)((color >> 8) & 0xFFu);
}

static pr_u8 pr_scene3d_color_b(pr_u32 color)
{
    return (pr_u8)(color & 0xFFu);
}

static pr_u32 pr_scene3d_read_argb32_word(const void *row, int x)
{
    pr_u32 value;
    const pr_u8 *base;

    base = (const pr_u8 *)row;
    memcpy(&value, base + ((size_t)x * 4u), sizeof(value));
    return value;
}

static void pr_scene3d_write_argb32_word(void *row, int x, pr_u32 value)
{
    pr_u8 *base;

    base = (pr_u8 *)row;
    memcpy(base + ((size_t)x * 4u), &value, sizeof(value));
}

static pr_u32 pr_scene3d_blend_over(pr_u32 dst, pr_u32 src)
{
    pr_u32 src_a;
    pr_u32 dst_a;
    pr_u32 inv_src_a;
    pr_u32 out_a;
    pr_u32 src_rp;
    pr_u32 src_gp;
    pr_u32 src_bp;
    pr_u32 dst_rp;
    pr_u32 dst_gp;
    pr_u32 dst_bp;
    pr_u32 out_rp;
    pr_u32 out_gp;
    pr_u32 out_bp;
    pr_u8 out_r;
    pr_u8 out_g;
    pr_u8 out_b;

    src_a = (pr_u32)pr_scene3d_color_a(src);
    if (src_a == 0u) {
        return dst;
    }

    dst_a = (pr_u32)pr_scene3d_color_a(dst);
    inv_src_a = 255u - src_a;

    src_rp = (pr_u32)pr_scene3d_color_r(src) * src_a;
    src_gp = (pr_u32)pr_scene3d_color_g(src) * src_a;
    src_bp = (pr_u32)pr_scene3d_color_b(src) * src_a;

    dst_rp = (pr_u32)pr_scene3d_color_r(dst) * dst_a;
    dst_gp = (pr_u32)pr_scene3d_color_g(dst) * dst_a;
    dst_bp = (pr_u32)pr_scene3d_color_b(dst) * dst_a;

    out_a = src_a + ((dst_a * inv_src_a + 127u) / 255u);
    out_rp = src_rp + ((dst_rp * inv_src_a + 127u) / 255u);
    out_gp = src_gp + ((dst_gp * inv_src_a + 127u) / 255u);
    out_bp = src_bp + ((dst_bp * inv_src_a + 127u) / 255u);

    if (out_a == 0u) {
        return 0u;
    }

    out_r = (pr_u8)((out_rp + (out_a / 2u)) / out_a);
    out_g = (pr_u8)((out_gp + (out_a / 2u)) / out_a);
    out_b = (pr_u8)((out_bp + (out_a / 2u)) / out_a);

    return pr_scene3d_pack_argb((pr_u8)out_a, out_r, out_g, out_b);
}

static void pr_scene3d_write_pixel(PR_Scene3DTarget *target, int x, int y, pr_u32 color)
{
    pr_u8 *row;

    if (!target || !target->color.pixels) {
        return;
    }
    if (x < 0 || y < 0 || x >= target->color.width || y >= target->color.height) {
        return;
    }

    row = ((pr_u8 *)target->color.pixels) + ((size_t)y * (size_t)target->color.stride_bytes);
    if (pr_scene3d_color_a(color) >= 255u) {
        pr_scene3d_write_argb32_word(row, x, color);
    } else {
        pr_u32 dst;
        dst = pr_scene3d_read_argb32_word(row, x);
        pr_scene3d_write_argb32_word(row, x, pr_scene3d_blend_over(dst, color));
    }
}

static void pr_scene3d_draw_line(PR_Scene3DTarget *target,
                                 int x0,
                                 int y0,
                                 int x1,
                                 int y1,
                                 pr_u32 color)
{
    int dx;
    int dy;
    int sx;
    int sy;
    int err;
    int e2;

    dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    dy = (y1 > y0) ? (y1 - y0) : (y0 - y1);
    sx = (x0 < x1) ? 1 : -1;
    sy = (y0 < y1) ? 1 : -1;
    err = dx - dy;

    for (;;) {
        pr_scene3d_write_pixel(target, x0, y0, color);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        e2 = err << 1;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

static pr_u32 pr_scene3d_average_color(pr_u32 a, pr_u32 b, pr_u32 c)
{
    pr_u32 aa;
    pr_u32 rr;
    pr_u32 gg;
    pr_u32 bb;

    aa = ((pr_u32)pr_scene3d_color_a(a) +
          (pr_u32)pr_scene3d_color_a(b) +
          (pr_u32)pr_scene3d_color_a(c)) / 3u;
    rr = ((pr_u32)pr_scene3d_color_r(a) +
          (pr_u32)pr_scene3d_color_r(b) +
          (pr_u32)pr_scene3d_color_r(c)) / 3u;
    gg = ((pr_u32)pr_scene3d_color_g(a) +
          (pr_u32)pr_scene3d_color_g(b) +
          (pr_u32)pr_scene3d_color_g(c)) / 3u;
    bb = ((pr_u32)pr_scene3d_color_b(a) +
          (pr_u32)pr_scene3d_color_b(b) +
          (pr_u32)pr_scene3d_color_b(c)) / 3u;

    return pr_scene3d_pack_argb((pr_u8)aa, (pr_u8)rr, (pr_u8)gg, (pr_u8)bb);
}

static long pr_scene3d_edge(int ax, int ay, int bx, int by, int px, int py)
{
    long abx;
    long aby;
    long apx;
    long apy;

    abx = (long)bx - (long)ax;
    aby = (long)by - (long)ay;
    apx = (long)px - (long)ax;
    apy = (long)py - (long)ay;
    return (apx * aby) - (apy * abx);
}

static pr_fixed pr_scene3d_triangle_depth(const PR_Scene3DProjectedVertex *v0,
                                          const PR_Scene3DProjectedVertex *v1,
                                          const PR_Scene3DProjectedVertex *v2,
                                          long w0,
                                          long w1,
                                          long w2,
                                          long area)
{
#if LONG_MAX > 2147483647L
    long numerator;

    numerator = ((long)v0->z * w0) + ((long)v1->z * w1) + ((long)v2->z * w2);
    if (area == 0L) {
        return v0->z;
    }
    return (pr_fixed)(numerator / area);
#else
    (void)w0;
    (void)w1;
    (void)w2;
    (void)area;
    return (pr_fixed)((v0->z + v1->z + v2->z) / 3);
#endif
}

static void pr_scene3d_fill_triangle(PR_Scene3DTarget *target,
                                     const PR_Scene3DProjectedVertex *v0,
                                     const PR_Scene3DProjectedVertex *v1,
                                     const PR_Scene3DProjectedVertex *v2,
                                     pr_u32 color,
                                     unsigned int flags)
{
    int min_x;
    int min_y;
    int max_x;
    int max_y;
    int x;
    int y;
    long area;
    int positive;

    area = pr_scene3d_edge(v0->x, v0->y, v1->x, v1->y, v2->x, v2->y);
    if (area == 0L) {
        return;
    }
    if ((flags & PR_SCENE3D_CULL_BACK) != 0u && area >= 0L) {
        return;
    }

    min_x = v0->x;
    if (v1->x < min_x) min_x = v1->x;
    if (v2->x < min_x) min_x = v2->x;
    min_y = v0->y;
    if (v1->y < min_y) min_y = v1->y;
    if (v2->y < min_y) min_y = v2->y;

    max_x = v0->x;
    if (v1->x > max_x) max_x = v1->x;
    if (v2->x > max_x) max_x = v2->x;
    max_y = v0->y;
    if (v1->y > max_y) max_y = v1->y;
    if (v2->y > max_y) max_y = v2->y;

    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x >= target->color.width) max_x = target->color.width - 1;
    if (max_y >= target->color.height) max_y = target->color.height - 1;

    positive = (area > 0L) ? 1 : 0;
    for (y = min_y; y <= max_y; ++y) {
        for (x = min_x; x <= max_x; ++x) {
            long w0;
            long w1;
            long w2;
            int inside;
            pr_fixed z;

            w0 = pr_scene3d_edge(v1->x, v1->y, v2->x, v2->y, x, y);
            w1 = pr_scene3d_edge(v2->x, v2->y, v0->x, v0->y, x, y);
            w2 = pr_scene3d_edge(v0->x, v0->y, v1->x, v1->y, x, y);

            if (positive) {
                inside = (w0 >= 0L && w1 >= 0L && w2 >= 0L) ? 1 : 0;
            } else {
                inside = (w0 <= 0L && w1 <= 0L && w2 <= 0L) ? 1 : 0;
            }
            if (!inside) {
                continue;
            }

            z = pr_scene3d_triangle_depth(v0, v1, v2, w0, w1, w2, area);
            if ((flags & PR_SCENE3D_DEPTH_TEST) != 0u && target->depth) {
                pr_fixed *row;
                row = target->depth + ((size_t)y * (size_t)target->depth_stride);
                if (z >= row[x]) {
                    continue;
                }
                if ((flags & PR_SCENE3D_DEPTH_WRITE) != 0u) {
                    row[x] = z;
                }
            }

            pr_scene3d_write_pixel(target, x, y, color);
        }
    }
}

static void pr_scene3d_transform_point(const PR_Mat4Fx *mat,
                                       const PR_Vec3Fx *point,
                                       PR_Vec4Fx *out_point)
{
    const PR_Mat4Fx *use_mat;
    PR_Mat4Fx identity;

    if (!out_point || !point) {
        return;
    }

    if (mat) {
        use_mat = mat;
    } else {
        pr_scene3d_mat_identity(&identity);
        use_mat = &identity;
    }

    out_point->x = (pr_fixed)(pr_fixed_mul(use_mat->m[0], point->x) +
                              pr_fixed_mul(use_mat->m[1], point->y) +
                              pr_fixed_mul(use_mat->m[2], point->z) +
                              use_mat->m[3]);
    out_point->y = (pr_fixed)(pr_fixed_mul(use_mat->m[4], point->x) +
                              pr_fixed_mul(use_mat->m[5], point->y) +
                              pr_fixed_mul(use_mat->m[6], point->z) +
                              use_mat->m[7]);
    out_point->z = (pr_fixed)(pr_fixed_mul(use_mat->m[8], point->x) +
                              pr_fixed_mul(use_mat->m[9], point->y) +
                              pr_fixed_mul(use_mat->m[10], point->z) +
                              use_mat->m[11]);
    out_point->w = (pr_fixed)(pr_fixed_mul(use_mat->m[12], point->x) +
                              pr_fixed_mul(use_mat->m[13], point->y) +
                              pr_fixed_mul(use_mat->m[14], point->z) +
                              use_mat->m[15]);
}

static void pr_scene3d_project_vertex(PR_Scene3DProjectedVertex *out_vertex,
                                      const PR_Scene3DTarget *target,
                                      const PR_Mat4Fx *model_view,
                                      const PR_Scene3DCamera *camera,
                                      const PR_Scene3DVertex *vertex)
{
    PR_Vec4Fx transformed;
    pr_fixed cx;
    pr_fixed cy;
    pr_fixed sx;
    pr_fixed sy;

    out_vertex->valid = 0;
    pr_scene3d_transform_point(model_view, &vertex->position, &transformed);

    if (transformed.w != 0 && transformed.w != PR_FIXED_ONE) {
        transformed.x = pr_fixed_div(transformed.x, transformed.w);
        transformed.y = pr_fixed_div(transformed.y, transformed.w);
        transformed.z = pr_fixed_div(transformed.z, transformed.w);
    }

    if (transformed.z <= camera->near_z || transformed.z >= camera->far_z) {
        return;
    }

    cx = pr_fixed_from_int(target->color.width / 2);
    cy = pr_fixed_from_int(target->color.height / 2);
    sx = (pr_fixed)(cx + pr_fixed_div(pr_fixed_mul(transformed.x, camera->focal_length), transformed.z));
    sy = (pr_fixed)(cy - pr_fixed_div(pr_fixed_mul(transformed.y, camera->focal_length), transformed.z));

    out_vertex->x = pr_fixed_to_int_round(sx);
    out_vertex->y = pr_fixed_to_int_round(sy);
    out_vertex->z = transformed.z;
    out_vertex->color = vertex->color;
    out_vertex->valid = 1;
}

void pr_scene3d_target_init(PR_Scene3DTarget *out_target,
                            void *pixels,
                            int width,
                            int height,
                            int stride_bytes,
                            pr_fixed *depth,
                            int depth_stride)
{
    if (!out_target) {
        return;
    }

    memset(out_target, 0, sizeof(*out_target));
    out_target->color.pixels = pixels;
    out_target->color.width = width;
    out_target->color.height = height;
    out_target->color.stride_bytes = stride_bytes;
    out_target->color.format = PR_PIXEL_ARGB8888;
    out_target->depth = depth;
    out_target->depth_stride = (depth_stride > 0) ? depth_stride : width;
}

void pr_scene3d_camera_default(PR_Scene3DCamera *out_camera,
                               int target_width,
                               int target_height)
{
    int min_dim;

    if (!out_camera) {
        return;
    }

    min_dim = (target_width < target_height) ? target_width : target_height;
    if (min_dim <= 0) {
        min_dim = 1;
    }

    out_camera->focal_length = pr_fixed_from_int(min_dim / 2);
    out_camera->near_z = pr_fixed_from_ratio(1, 10);
    out_camera->far_z = pr_fixed_from_int(1024);
}

void pr_scene3d_clear_color(PR_Scene3DTarget *target, pr_u32 color)
{
    int x;
    int y;

    if (!target || !target->color.pixels || target->color.format != PR_PIXEL_ARGB8888) {
        return;
    }

    for (y = 0; y < target->color.height; ++y) {
        pr_u8 *row;
        row = ((pr_u8 *)target->color.pixels) + ((size_t)y * (size_t)target->color.stride_bytes);
        for (x = 0; x < target->color.width; ++x) {
            pr_scene3d_write_argb32_word(row, x, color);
        }
    }
}

void pr_scene3d_clear_depth(PR_Scene3DTarget *target, pr_fixed depth_value)
{
    int x;
    int y;

    if (!target || !target->depth) {
        return;
    }

    for (y = 0; y < target->color.height; ++y) {
        pr_fixed *row;
        row = target->depth + ((size_t)y * (size_t)target->depth_stride);
        for (x = 0; x < target->color.width; ++x) {
            row[x] = depth_value;
        }
    }
}

void pr_scene3d_mat_identity(PR_Mat4Fx *out_mat)
{
    int i;

    if (!out_mat) {
        return;
    }

    for (i = 0; i < 16; ++i) {
        out_mat->m[i] = 0;
    }
    out_mat->m[0] = PR_FIXED_ONE;
    out_mat->m[5] = PR_FIXED_ONE;
    out_mat->m[10] = PR_FIXED_ONE;
    out_mat->m[15] = PR_FIXED_ONE;
}

void pr_scene3d_mat_mul(PR_Mat4Fx *out_mat,
                        const PR_Mat4Fx *a,
                        const PR_Mat4Fx *b)
{
    PR_Mat4Fx tmp;
    int r;
    int c;
    int k;

    if (!out_mat || !a || !b) {
        return;
    }

    for (r = 0; r < 4; ++r) {
        for (c = 0; c < 4; ++c) {
            pr_fixed acc;
            acc = 0;
            for (k = 0; k < 4; ++k) {
                acc = (pr_fixed)(acc + pr_fixed_mul(a->m[r * 4 + k], b->m[k * 4 + c]));
            }
            tmp.m[r * 4 + c] = acc;
        }
    }

    *out_mat = tmp;
}

void pr_scene3d_mat_translate(PR_Mat4Fx *out_mat,
                              pr_fixed tx,
                              pr_fixed ty,
                              pr_fixed tz)
{
    pr_scene3d_mat_identity(out_mat);
    if (!out_mat) {
        return;
    }
    out_mat->m[3] = tx;
    out_mat->m[7] = ty;
    out_mat->m[11] = tz;
}

void pr_scene3d_mat_scale(PR_Mat4Fx *out_mat,
                          pr_fixed sx,
                          pr_fixed sy,
                          pr_fixed sz)
{
    pr_scene3d_mat_identity(out_mat);
    if (!out_mat) {
        return;
    }
    out_mat->m[0] = sx;
    out_mat->m[5] = sy;
    out_mat->m[10] = sz;
}

void pr_scene3d_mat_rotate_x(PR_Mat4Fx *out_mat, pr_fixed turns)
{
    pr_fixed s;
    pr_fixed c;

    pr_scene3d_mat_identity(out_mat);
    if (!out_mat) {
        return;
    }

    s = pr_fixed_sin_turns(turns);
    c = pr_fixed_cos_turns(turns);
    out_mat->m[5] = c;
    out_mat->m[6] = (pr_fixed)(-s);
    out_mat->m[9] = s;
    out_mat->m[10] = c;
}

void pr_scene3d_mat_rotate_y(PR_Mat4Fx *out_mat, pr_fixed turns)
{
    pr_fixed s;
    pr_fixed c;

    pr_scene3d_mat_identity(out_mat);
    if (!out_mat) {
        return;
    }

    s = pr_fixed_sin_turns(turns);
    c = pr_fixed_cos_turns(turns);
    out_mat->m[0] = c;
    out_mat->m[2] = s;
    out_mat->m[8] = (pr_fixed)(-s);
    out_mat->m[10] = c;
}

void pr_scene3d_mat_rotate_z(PR_Mat4Fx *out_mat, pr_fixed turns)
{
    pr_fixed s;
    pr_fixed c;

    pr_scene3d_mat_identity(out_mat);
    if (!out_mat) {
        return;
    }

    s = pr_fixed_sin_turns(turns);
    c = pr_fixed_cos_turns(turns);
    out_mat->m[0] = c;
    out_mat->m[1] = (pr_fixed)(-s);
    out_mat->m[4] = s;
    out_mat->m[5] = c;
}

int pr_scene3d_draw_indexed(PR_Scene3DTarget *target,
                            const PR_Mat4Fx *model_view,
                            const PR_Scene3DCamera *camera,
                            const PR_Scene3DVertex *vertices,
                            int vertex_count,
                            const pr_u16 *indices,
                            int index_count,
                            unsigned int flags)
{
    PR_Scene3DProjectedVertex *projected;
    int i;

    if (!target || !camera || !vertices || !indices) {
        return PR_ERR_INVALID_ARG;
    }
    if (vertex_count <= 0 || index_count <= 0 || (index_count % 3) != 0) {
        return PR_ERR_INVALID_ARG;
    }
    if (!target->color.pixels || target->color.width <= 0 || target->color.height <= 0 ||
        target->color.stride_bytes < (target->color.width * 4) ||
        target->color.format != PR_PIXEL_ARGB8888) {
        return PR_ERR_INVALID_ARG;
    }
    if (((flags & PR_SCENE3D_DEPTH_TEST) != 0u || (flags & PR_SCENE3D_DEPTH_WRITE) != 0u) && !target->depth) {
        return PR_ERR_INVALID_ARG;
    }

    projected = (PR_Scene3DProjectedVertex *)calloc((size_t)vertex_count,
                                                    sizeof(PR_Scene3DProjectedVertex));
    if (!projected) {
        return PR_ERR_OOM;
    }

    for (i = 0; i < vertex_count; ++i) {
        pr_scene3d_project_vertex(&projected[i], target, model_view, camera, &vertices[i]);
    }

    for (i = 0; i < index_count; i += 3) {
        int i0;
        int i1;
        int i2;
        PR_Scene3DProjectedVertex *v0;
        PR_Scene3DProjectedVertex *v1;
        PR_Scene3DProjectedVertex *v2;
        pr_u32 color;

        i0 = (int)indices[i + 0];
        i1 = (int)indices[i + 1];
        i2 = (int)indices[i + 2];
        if (i0 < 0 || i1 < 0 || i2 < 0 || i0 >= vertex_count || i1 >= vertex_count || i2 >= vertex_count) {
            free(projected);
            return PR_ERR_INVALID_ARG;
        }

        v0 = &projected[i0];
        v1 = &projected[i1];
        v2 = &projected[i2];
        if (!v0->valid || !v1->valid || !v2->valid) {
            continue;
        }

        color = pr_scene3d_average_color(v0->color, v1->color, v2->color);
        pr_scene3d_fill_triangle(target, v0, v1, v2, color, flags);
        if ((flags & PR_SCENE3D_WIREFRAME) != 0u) {
            pr_scene3d_draw_line(target, v0->x, v0->y, v1->x, v1->y, color);
            pr_scene3d_draw_line(target, v1->x, v1->y, v2->x, v2->y, color);
            pr_scene3d_draw_line(target, v2->x, v2->y, v0->x, v0->y, color);
        }
    }

    free(projected);
    return PR_OK;
}
