#include "vs2d_visual_stack.h"

#include <string.h>

#include "rendimental_internal.h"

/* ------------------------------------------------------------------------- */
/* Helpers                                                                   */
/* ------------------------------------------------------------------------- */

static unsigned long vs2d_align_up_ulong(unsigned long value, unsigned long alignment)
{
    unsigned long mask;

    if (alignment == 0UL) {
        return value;
    }

    mask = alignment - 1UL;
    return (value + mask) & ~mask;
}

static void vs2d_reset_frame_status(VS2D_Stack *stack)
{
    if (!stack) {
        return;
    }

    stack->runtime.last_error = VS2D_STATUS_OK;
    stack->runtime.last_warning = VS2D_STATUS_OK;
}

static void vs2d_set_error(VS2D_Stack *stack, VS2D_Status status)
{
    if (!stack || status == VS2D_STATUS_OK) {
        return;
    }

    if (stack->runtime.last_error == VS2D_STATUS_OK) {
        stack->runtime.last_error = status;
    }
}

static void vs2d_set_warning(VS2D_Stack *stack, VS2D_Status status)
{
    if (!stack || status == VS2D_STATUS_OK) {
        return;
    }

    stack->runtime.last_warning = status;
    stack->runtime.warning_count += 1UL;
}

static int vs2d_texture_find_first_fit(const VS2D_Stack *stack,
                                       const VS2D_TextureSlot *ignore_slot,
                                       unsigned long size,
                                       unsigned long alignment,
                                       unsigned long *out_offset)
{
    unsigned long cursor;

    if (!stack || !out_offset) {
        return 0;
    }

    cursor = 0UL;
    for (;;) {
        unsigned long candidate;
        unsigned long next_start;
        unsigned long overlap_end;
        int has_overlap;
        unsigned short i;

        candidate = vs2d_align_up_ulong(cursor, alignment);
        if (candidate > stack->texture_bank.capacity) {
            return 0;
        }

        next_start = stack->texture_bank.capacity;
        overlap_end = 0UL;
        has_overlap = 0;

        for (i = 0; i < stack->texture_bank.active_limit; ++i) {
            const VS2D_TextureSlot *slot;
            unsigned long start;
            unsigned long end;

            slot = &stack->texture_bank.slots[i];
            if (!slot->in_use || slot == ignore_slot || slot->storage_bytes == 0UL) {
                continue;
            }

            start = slot->storage_offset;
            end = start + slot->storage_bytes;

            if (end <= candidate) {
                continue;
            }

            if (start <= candidate && candidate < end) {
                if (!has_overlap || end > overlap_end) {
                    overlap_end = end;
                }
                has_overlap = 1;
            } else if (start > candidate && start < next_start) {
                next_start = start;
            }
        }

        if (has_overlap) {
            cursor = overlap_end;
            continue;
        }

        if (candidate + size <= next_start && candidate + size <= stack->texture_bank.capacity) {
            *out_offset = candidate;
            return 1;
        }

        if (next_start >= stack->texture_bank.capacity) {
            return 0;
        }

        cursor = next_start;
    }
}

static void *vs2d_texture_reserve(VS2D_Stack *stack,
                                  VS2D_TextureSlot *slot,
                                  unsigned long required)
{
    unsigned long offset;

    if (!stack || !slot || !stack->texture_bank.memory) {
        return (void*)0;
    }

    if (required == 0UL) {
        required = 1UL;
    }

    if (slot->storage && slot->storage_bytes >= required) {
        slot->storage_bytes = required;
        return slot->storage;
    }

    if (!vs2d_texture_find_first_fit(stack,
                                     slot,
                                     required,
                                     (unsigned long)sizeof(void*),
                                     &offset)) {
        return (void*)0;
    }

    slot->storage_offset = offset;
    slot->storage_bytes = required;
    slot->storage = (void*)(stack->texture_bank.memory + offset);
    return slot->storage;
}

/* ------------------------------------------------------------------------- */
/* Helpers                                                                   */
/* ------------------------------------------------------------------------- */

static int vs2d_abs_i(int value)
{
    return (value < 0) ? -value : value;
}

static unsigned long vs2d_rgba_from_gr_color(GR_Color color)
{
    return IMG_RGBA((unsigned long)GR_COLOR_R(color),
                    (unsigned long)GR_COLOR_G(color),
                    (unsigned long)GR_COLOR_B(color),
                    (unsigned long)GR_COLOR_A(color));
}

static IMG_BlendMode vs2d_img_blend_from_gr(int mode)
{
    if (mode == GR_BLEND_ALPHA) {
        return IMG_BLEND_ALPHA;
    }
    return IMG_BLEND_COPY;
}

static void vs2d_reset_state(VS2D_Stack *stack)
{
    if (!stack) {
        return;
    }

    stack->render.blend_mode = GR_BLEND_OPAQUE;
    stack->render.scissor_enabled = 0;
    stack->render.scissor_rect.x = 0;
    stack->render.scissor_rect.y = 0;
    stack->render.scissor_rect.w = 0;
    stack->render.scissor_rect.h = 0;
    stack->render.current_layer = 0;

    gr_transform_identity(stack->render.transform);
}

static void vs2d_apply_transform(const VS2D_Stack *stack,
                                 gr_num x,
                                 gr_num y,
                                 int *out_x,
                                 int *out_y)
{
    gr_num tx;
    gr_num ty;

    if (!out_x || !out_y) {
        return;
    }

    tx = x;
    ty = y;

    if (stack) {
        tx += (stack->render.transform[4] >> GR_FIXED_SHIFT);
        ty += (stack->render.transform[5] >> GR_FIXED_SHIFT);
    }

    *out_x = (int)tx;
    *out_y = (int)ty;
}

static int vs2d_intersect_clip(const VS2D_Stack *stack,
                               int *x0,
                               int *y0,
                               int *x1,
                               int *y1)
{
    int clip_x0;
    int clip_y0;
    int clip_x1;
    int clip_y1;

    if (!stack || !x0 || !y0 || !x1 || !y1) {
        return 0;
    }

    clip_x0 = 0;
    clip_y0 = 0;
    clip_x1 = (int)stack->render.target_surface.width;
    clip_y1 = (int)stack->render.target_surface.height;

    if (stack->render.scissor_enabled) {
        int sx0;
        int sy0;
        int sx1;
        int sy1;

        sx0 = stack->render.scissor_rect.x;
        sy0 = stack->render.scissor_rect.y;
        sx1 = sx0 + (int)stack->render.scissor_rect.w;
        sy1 = sy0 + (int)stack->render.scissor_rect.h;

        if (sx0 > clip_x0) clip_x0 = sx0;
        if (sy0 > clip_y0) clip_y0 = sy0;
        if (sx1 < clip_x1) clip_x1 = sx1;
        if (sy1 < clip_y1) clip_y1 = sy1;
    }

    if (*x0 < clip_x0) *x0 = clip_x0;
    if (*y0 < clip_y0) *y0 = clip_y0;
    if (*x1 > clip_x1) *x1 = clip_x1;
    if (*y1 > clip_y1) *y1 = clip_y1;

    if (*x0 >= *x1 || *y0 >= *y1) {
        return 0;
    }

    return 1;
}

static int vs2d_plot_rgba(VS2D_Stack *stack, int x, int y, unsigned long rgba)
{
    return img_write_pixel(&stack->render.target_surface,
                           x,
                           y,
                           rgba,
                           vs2d_img_blend_from_gr(stack->render.blend_mode));
}

static void vs2d_draw_line_rgba(VS2D_Stack *stack,
                                int x0,
                                int y0,
                                int x1,
                                int y1,
                                unsigned long rgba)
{
    int dx;
    int dy;
    int sx;
    int sy;
    int err;
    int e2;

    if (!stack) {
        return;
    }

    dx = vs2d_abs_i(x1 - x0);
    dy = vs2d_abs_i(y1 - y0);
    sx = (x0 < x1) ? 1 : -1;
    sy = (y0 < y1) ? 1 : -1;
    err = dx - dy;

    for (;;) {
        (void)vs2d_plot_rgba(stack, x0, y0, rgba);
        if (x0 == x1 && y0 == y1) {
            break;
        }

        e2 = err + err;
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

static void vs2d_fill_rect_rgba(VS2D_Stack *stack,
                                int x,
                                int y,
                                int w,
                                int h,
                                unsigned long rgba)
{
    int x0;
    int y0;
    int x1;
    int y1;

    if (!stack || w <= 0 || h <= 0) {
        return;
    }

    x0 = x;
    y0 = y;
    x1 = x + w;
    y1 = y + h;

    if (!vs2d_intersect_clip(stack, &x0, &y0, &x1, &y1)) {
        return;
    }

    if (stack->render.blend_mode == GR_BLEND_OPAQUE) {
        IMG_Rect rect;
        img_rect_make(&rect,
                      x0,
                      y0,
                      (unsigned short)(x1 - x0),
                      (unsigned short)(y1 - y0));
        (void)img_fill_rect(&stack->render.target_surface, &rect, rgba);
        return;
    }

    {
        int yy;
        int xx;
        for (yy = y0; yy < y1; ++yy) {
            for (xx = x0; xx < x1; ++xx) {
                (void)vs2d_plot_rgba(stack, xx, yy, rgba);
            }
        }
    }
}

static long vs2d_edge_fn(long ax,
                         long ay,
                         long bx,
                         long by,
                         long cx,
                         long cy)
{
    return (cx - ax) * (by - ay) - (cy - ay) * (bx - ax);
}

static void vs2d_fill_triangle_rgba(VS2D_Stack *stack,
                                    int x0,
                                    int y0,
                                    int x1,
                                    int y1,
                                    int x2,
                                    int y2,
                                    unsigned long rgba)
{
    int min_x;
    int min_y;
    int max_x;
    int max_y;
    int x;
    int y;
    long area;

    if (!stack) {
        return;
    }

    min_x = x0;
    if (x1 < min_x) min_x = x1;
    if (x2 < min_x) min_x = x2;

    min_y = y0;
    if (y1 < min_y) min_y = y1;
    if (y2 < min_y) min_y = y2;

    max_x = x0;
    if (x1 > max_x) max_x = x1;
    if (x2 > max_x) max_x = x2;

    max_y = y0;
    if (y1 > max_y) max_y = y1;
    if (y2 > max_y) max_y = y2;

    max_x += 1;
    max_y += 1;

    if (!vs2d_intersect_clip(stack, &min_x, &min_y, &max_x, &max_y)) {
        return;
    }

    area = vs2d_edge_fn((long)x0, (long)y0,
                        (long)x1, (long)y1,
                        (long)x2, (long)y2);
    if (area == 0L) {
        vs2d_draw_line_rgba(stack, x0, y0, x1, y1, rgba);
        vs2d_draw_line_rgba(stack, x1, y1, x2, y2, rgba);
        vs2d_draw_line_rgba(stack, x2, y2, x0, y0, rgba);
        return;
    }

    for (y = min_y; y < max_y; ++y) {
        for (x = min_x; x < max_x; ++x) {
            long w0;
            long w1;
            long w2;

            w0 = vs2d_edge_fn((long)x1, (long)y1, (long)x2, (long)y2, (long)x, (long)y);
            w1 = vs2d_edge_fn((long)x2, (long)y2, (long)x0, (long)y0, (long)x, (long)y);
            w2 = vs2d_edge_fn((long)x0, (long)y0, (long)x1, (long)y1, (long)x, (long)y);

            if (area > 0L) {
                if (w0 >= 0L && w1 >= 0L && w2 >= 0L) {
                    (void)vs2d_plot_rgba(stack, x, y, rgba);
                }
            } else {
                if (w0 <= 0L && w1 <= 0L && w2 <= 0L) {
                    (void)vs2d_plot_rgba(stack, x, y, rgba);
                }
            }
        }
    }
}

static void vs2d_draw_circle_rgba(VS2D_Stack *stack,
                                  int cx,
                                  int cy,
                                  int radius,
                                  int filled,
                                  unsigned long rgba)
{
    int x;
    int y;
    int d;

    if (!stack || radius < 0) {
        return;
    }

    x = radius;
    y = 0;
    d = 1 - radius;

    while (x >= y) {
        if (filled) {
            vs2d_fill_rect_rgba(stack, cx - x, cy + y, x + x + 1, 1, rgba);
            vs2d_fill_rect_rgba(stack, cx - x, cy - y, x + x + 1, 1, rgba);
            vs2d_fill_rect_rgba(stack, cx - y, cy + x, y + y + 1, 1, rgba);
            vs2d_fill_rect_rgba(stack, cx - y, cy - x, y + y + 1, 1, rgba);
        } else {
            (void)vs2d_plot_rgba(stack, cx + x, cy + y, rgba);
            (void)vs2d_plot_rgba(stack, cx + y, cy + x, rgba);
            (void)vs2d_plot_rgba(stack, cx - y, cy + x, rgba);
            (void)vs2d_plot_rgba(stack, cx - x, cy + y, rgba);
            (void)vs2d_plot_rgba(stack, cx - x, cy - y, rgba);
            (void)vs2d_plot_rgba(stack, cx - y, cy - x, rgba);
            (void)vs2d_plot_rgba(stack, cx + y, cy - x, rgba);
            (void)vs2d_plot_rgba(stack, cx + x, cy - y, rgba);
        }

        y += 1;
        if (d < 0) {
            d += (y << 1) + 1;
        } else {
            x -= 1;
            d += ((y - x) << 1) + 1;
        }
    }
}

static int vs2d_grfmt_to_imgfmt(int gr_fmt, IMG_PixelFormat *out_img_fmt)
{
    if (!out_img_fmt) {
        return 0;
    }

    switch (gr_fmt) {
    case GR_PIXFMT_RGBA8888:
        *out_img_fmt = IMG_FMT_RGBA8888;
        return 1;
    case GR_PIXFMT_RGB565:
        *out_img_fmt = IMG_FMT_RGB565;
        return 1;
    default:
        *out_img_fmt = IMG_FMT_UNKNOWN;
        return 0;
    }
}

static VS2D_TextureSlot *vs2d_find_texture(VS2D_Stack *stack, GR_TexId tex_id)
{
    unsigned short i;

    if (!stack || tex_id <= 0) {
        return (VS2D_TextureSlot*)0;
    }

    for (i = 0; i < stack->texture_bank.active_limit; ++i) {
        if (stack->texture_bank.slots[i].in_use && stack->texture_bank.slots[i].tex_id == tex_id) {
            return &stack->texture_bank.slots[i];
        }
    }

    return (VS2D_TextureSlot*)0;
}

static VS2D_TextureSlot *vs2d_alloc_texture_slot(VS2D_Stack *stack)
{
    unsigned short i;

    if (!stack) {
        return (VS2D_TextureSlot*)0;
    }

    for (i = 0; i < stack->texture_bank.active_limit; ++i) {
        if (!stack->texture_bank.slots[i].in_use) {
            return &stack->texture_bank.slots[i];
        }
    }

    return (VS2D_TextureSlot*)0;
}

static int vs2d_texture_define(VS2D_Stack *stack,
                               GR_TexId tex_id,
                               gr_num width,
                               gr_num height,
                               int format,
                               int stride_bytes,
                               const void *pixels)
{
    VS2D_TextureSlot *slot;
    VS2D_TextureSlot saved_slot;
    IMG_PixelFormat img_fmt;
    IMG_Surface bound_surface;
    unsigned long required;
    void *storage;

    if (!stack || tex_id <= 0 || width <= 0 || height <= 0) {
        vs2d_set_error(stack, VS2D_STATUS_ERR_INTERNAL);
        return 0;
    }

    if (!vs2d_grfmt_to_imgfmt(format, &img_fmt)) {
        vs2d_set_error(stack, VS2D_STATUS_ERR_TEXTURE_FORMAT);
        return 0;
    }

    slot = vs2d_find_texture(stack, tex_id);
    if (!slot) {
        slot = vs2d_alloc_texture_slot(stack);
    }
    if (!slot) {
        vs2d_set_error(stack, VS2D_STATUS_ERR_TEXTURE_LIMIT);
        return 0;
    }

    saved_slot = *slot;
    img_surface_reset(&bound_surface);

    required = img_surface_required_size((unsigned short)width,
                                         (unsigned short)height,
                                         img_fmt,
                                         (unsigned long)stride_bytes);

    storage = vs2d_texture_reserve(stack, slot, required);
    if (!storage) {
        *slot = saved_slot;
        vs2d_set_error(stack, VS2D_STATUS_ERR_TEXTURE_MEMORY);
        return 0;
    }

    if (img_surface_bind(&bound_surface,
                         storage,
                         required,
                         (unsigned short)width,
                         (unsigned short)height,
                         img_fmt,
                         (void*)0,
                         (void*)0) != IMG_OK) {
        *slot = saved_slot;
        vs2d_set_error(stack, VS2D_STATUS_ERR_TEXTURE_BIND);
        return 0;
    }

    if (pixels) {
        IMG_Surface src_surface;
        unsigned long src_pitch;

        img_surface_reset(&src_surface);
        src_pitch = (stride_bytes > 0) ? (unsigned long)stride_bytes
                                       : img_min_pitch((unsigned short)width, img_fmt);

        if (img_surface_wrap(&src_surface,
                             (unsigned short)width,
                             (unsigned short)height,
                             img_fmt,
                             (void*)pixels,
                             src_pitch,
                             (void*)0,
                             (void*)0) != IMG_OK) {
            *slot = saved_slot;
            vs2d_set_error(stack, VS2D_STATUS_ERR_TEXTURE_UPLOAD);
            return 0;
        }

        if (img_blit(&bound_surface,
                     0,
                     0,
                     &src_surface,
                     (const IMG_Rect*)0,
                     IMG_BLEND_COPY) != IMG_OK) {
            *slot = saved_slot;
            vs2d_set_error(stack, VS2D_STATUS_ERR_TEXTURE_UPLOAD);
            return 0;
        }
    } else if (img_clear(&bound_surface, IMG_RGBA(0, 0, 0, 0)) != IMG_OK) {
        *slot = saved_slot;
        vs2d_set_error(stack, VS2D_STATUS_ERR_TEXTURE_UPLOAD);
        return 0;
    }

    slot->surface = bound_surface;
    slot->in_use = 1;
    slot->tex_id = tex_id;
    return 1;
}

static int vs2d_texture_update(VS2D_Stack *stack,
                               GR_TexId tex_id,
                               gr_num x,
                               gr_num y,
                               gr_num w,
                               gr_num h,
                               int format,
                               int stride_bytes,
                               const void *pixels)
{
    VS2D_TextureSlot *slot;
    IMG_PixelFormat img_fmt;
    IMG_Surface src_surface;
    IMG_Rect src_rect;
    unsigned long src_pitch;

    if (!stack || !pixels || w <= 0 || h <= 0) {
        vs2d_set_error(stack, VS2D_STATUS_ERR_INTERNAL);
        return 0;
    }

    slot = vs2d_find_texture(stack, tex_id);
    if (!slot) {
        vs2d_set_error(stack, VS2D_STATUS_ERR_TEXTURE_NOT_FOUND);
        return 0;
    }

    if (!vs2d_grfmt_to_imgfmt(format, &img_fmt)) {
        vs2d_set_error(stack, VS2D_STATUS_ERR_TEXTURE_FORMAT);
        return 0;
    }

    img_surface_reset(&src_surface);
    src_pitch = (stride_bytes > 0)
             ? (unsigned long)stride_bytes
             : img_min_pitch((unsigned short)w, img_fmt);

    if (img_surface_wrap(&src_surface,
                         (unsigned short)w,
                         (unsigned short)h,
                         img_fmt,
                         (void*)pixels,
                         src_pitch,
                         (void*)0,
                         (void*)0) != IMG_OK) {
        vs2d_set_error(stack, VS2D_STATUS_ERR_TEXTURE_UPLOAD);
        return 0;
    }

    img_rect_make(&src_rect, 0, 0, (unsigned short)w, (unsigned short)h);
    if (img_blit(&slot->surface,
                 (int)x,
                 (int)y,
                 &src_surface,
                 &src_rect,
                 IMG_BLEND_COPY) != IMG_OK) {
        vs2d_set_error(stack, VS2D_STATUS_ERR_TEXTURE_UPLOAD);
        return 0;
    }

    return 1;
}

static void vs2d_texture_destroy(VS2D_Stack *stack, GR_TexId tex_id)
{
    VS2D_TextureSlot *slot;

    if (!stack) {
        return;
    }

    slot = vs2d_find_texture(stack, tex_id);
    if (!slot) {
        vs2d_set_error(stack, VS2D_STATUS_ERR_TEXTURE_NOT_FOUND);
        return;
    }

    img_surface_reset(&slot->surface);
    memset(slot, 0, sizeof(*slot));
}

static unsigned long vs2d_modulate_rgba(unsigned long src_rgba, GR_Color tint)
{
    unsigned long sr;
    unsigned long sg;
    unsigned long sb;
    unsigned long sa;
    unsigned long tr;
    unsigned long tg;
    unsigned long tb;
    unsigned long ta;

    sr = IMG_RGBA_R(src_rgba);
    sg = IMG_RGBA_G(src_rgba);
    sb = IMG_RGBA_B(src_rgba);
    sa = IMG_RGBA_A(src_rgba);

    tr = (unsigned long)GR_COLOR_R(tint);
    tg = (unsigned long)GR_COLOR_G(tint);
    tb = (unsigned long)GR_COLOR_B(tint);
    ta = (unsigned long)GR_COLOR_A(tint);

    sr = (sr * tr + 127UL) / 255UL;
    sg = (sg * tg + 127UL) / 255UL;
    sb = (sb * tb + 127UL) / 255UL;
    sa = (sa * ta + 127UL) / 255UL;

    return IMG_RGBA(sr, sg, sb, sa);
}

static void vs2d_draw_sprite(VS2D_Stack *stack, const GR_Command *cmd)
{
    VS2D_TextureSlot *slot;
    int x0;
    int y0;
    int x2;
    int y2;
    int dst_x;
    int dst_y;
    int dst_w;
    int dst_h;
    int clip_x0;
    int clip_y0;
    int clip_x1;
    int clip_y1;
    int src_u0;
    int src_v0;
    int src_u1;
    int src_v1;
    int src_w;
    int src_h;
    int flip_x;
    int flip_y;
    int x;
    int y;

    if (!stack || !cmd) {
        return;
    }

    slot = vs2d_find_texture(stack, cmd->data.sprite.tex_id);
    if (!slot || !slot->in_use) {
        unsigned long solid_rgba;
        int x1;
        int y1;
        int x3;
        int y3;

        vs2d_set_error(stack, VS2D_STATUS_ERR_TEXTURE_NOT_FOUND);

        vs2d_apply_transform(stack,
                             cmd->data.sprite.v[0].x,
                             cmd->data.sprite.v[0].y,
                             &x0,
                             &y0);
        vs2d_apply_transform(stack,
                             cmd->data.sprite.v[1].x,
                             cmd->data.sprite.v[1].y,
                             &x1,
                             &y1);
        vs2d_apply_transform(stack,
                             cmd->data.sprite.v[2].x,
                             cmd->data.sprite.v[2].y,
                             &x2,
                             &y2);
        vs2d_apply_transform(stack,
                             cmd->data.sprite.v[3].x,
                             cmd->data.sprite.v[3].y,
                             &x3,
                             &y3);
        solid_rgba = vs2d_rgba_from_gr_color(cmd->data.sprite.v[0].color);
        vs2d_fill_triangle_rgba(stack, x0, y0, x1, y1, x2, y2, solid_rgba);
        vs2d_fill_triangle_rgba(stack, x0, y0, x2, y2, x3, y3, solid_rgba);
        return;
    }

    vs2d_apply_transform(stack,
                         cmd->data.sprite.v[0].x,
                         cmd->data.sprite.v[0].y,
                         &x0,
                         &y0);
    vs2d_apply_transform(stack,
                         cmd->data.sprite.v[2].x,
                         cmd->data.sprite.v[2].y,
                         &x2,
                         &y2);

    dst_x = (x0 < x2) ? x0 : x2;
    dst_y = (y0 < y2) ? y0 : y2;
    dst_w = vs2d_abs_i(x2 - x0);
    dst_h = vs2d_abs_i(y2 - y0);

    if (dst_w <= 0 || dst_h <= 0) {
        return;
    }

    src_u0 = (int)cmd->data.sprite.v[0].u;
    src_v0 = (int)cmd->data.sprite.v[0].v;
    src_u1 = (int)cmd->data.sprite.v[2].u;
    src_v1 = (int)cmd->data.sprite.v[2].v;

    flip_x = (src_u1 < src_u0);
    flip_y = (src_v1 < src_v0);

    if (flip_x) {
        int tmp = src_u0;
        src_u0 = src_u1;
        src_u1 = tmp;
    }
    if (flip_y) {
        int tmp = src_v0;
        src_v0 = src_v1;
        src_v1 = tmp;
    }

    src_w = src_u1 - src_u0;
    src_h = src_v1 - src_v0;

    if (src_w <= 0 || src_h <= 0) {
        return;
    }

    clip_x0 = dst_x;
    clip_y0 = dst_y;
    clip_x1 = dst_x + dst_w;
    clip_y1 = dst_y + dst_h;

    if (!vs2d_intersect_clip(stack, &clip_x0, &clip_y0, &clip_x1, &clip_y1)) {
        return;
    }

    for (y = clip_y0; y < clip_y1; ++y) {
        int rel_y;
        int sample_v;

        rel_y = y - dst_y;
        sample_v = (rel_y * src_h) / dst_h;
        if (flip_y) {
            sample_v = src_h - 1 - sample_v;
        }
        sample_v += src_v0;

        for (x = clip_x0; x < clip_x1; ++x) {
            int rel_x;
            int sample_u;
            unsigned long src_rgba;
            unsigned long modulated_rgba;

            rel_x = x - dst_x;
            sample_u = (rel_x * src_w) / dst_w;
            if (flip_x) {
                sample_u = src_w - 1 - sample_u;
            }
            sample_u += src_u0;

            if (img_read_pixel(&slot->surface, sample_u, sample_v, &src_rgba) != IMG_OK) {
                continue;
            }

            modulated_rgba = vs2d_modulate_rgba(src_rgba, cmd->data.sprite.v[0].color);
            (void)vs2d_plot_rgba(stack, x, y, modulated_rgba);
        }
    }
}

static int vs2d_refresh_target(VS2D_Stack *stack)
{
    Ren_Result rr;

    if (!stack || !stack->backends.ren) {
        vs2d_set_error(stack, VS2D_STATUS_ERR_TARGET_UNAVAILABLE);
        return 0;
    }

    rr = ren_softfb_get_view(stack->backends.ren, &stack->render.softfb_view);
    if (rr != REN_OK) {
        vs2d_set_error(stack, VS2D_STATUS_ERR_TARGET_UNAVAILABLE);
        return 0;
    }

    if (img_surface_wrap(&stack->render.target_surface,
                         (unsigned short)stack->render.softfb_view.width,
                         (unsigned short)stack->render.softfb_view.height,
                         IMG_FMT_BGRA8888,
                         stack->render.softfb_view.pixels_bgra,
                         (unsigned long)stack->render.softfb_view.stride_bytes,
                         (void*)0,
                         (void*)0) != IMG_OK) {
        vs2d_set_error(stack, VS2D_STATUS_ERR_TARGET_UNAVAILABLE);
        return 0;
    }

    return 1;
}

static int vs2d_backend_get_caps(void *user_data, GR_Caps *out_caps)
{
    VS2D_Stack *stack;

    stack = (VS2D_Stack*)user_data;
    if (!stack || !out_caps) {
        return 0;
    }

    *out_caps = stack->render.caps;
    return 1;
}

static void vs2d_backend_submit(void *user_data, const GR_Command *cmd)
{
    VS2D_Stack *stack;

    stack = (VS2D_Stack*)user_data;
    if (!stack || !cmd) {
        return;
    }

    switch (cmd->type) {
    case GR_CMD_CLEAR:
        (void)img_clear(&stack->render.target_surface,
                        vs2d_rgba_from_gr_color(cmd->data.clear.color));
        break;

    case GR_CMD_SET_BLEND:
        stack->render.blend_mode = cmd->data.blend.mode;
        break;

    case GR_CMD_SET_TRANSFORM:
        memcpy(stack->render.transform,
               cmd->data.transform.m,
               sizeof(stack->render.transform));
        break;

    case GR_CMD_SET_SCISSOR:
        stack->render.scissor_enabled = 1;
        stack->render.scissor_rect.x = (int)cmd->data.scissor.rect.x;
        stack->render.scissor_rect.y = (int)cmd->data.scissor.rect.y;
        stack->render.scissor_rect.w = (unsigned short)cmd->data.scissor.rect.w;
        stack->render.scissor_rect.h = (unsigned short)cmd->data.scissor.rect.h;
        break;

    case GR_CMD_CLEAR_SCISSOR:
        stack->render.scissor_enabled = 0;
        break;

    case GR_CMD_TEX_CREATE:
        (void)vs2d_texture_define(stack,
                                  cmd->data.tex_create.tex_id,
                                  cmd->data.tex_create.width,
                                  cmd->data.tex_create.height,
                                  cmd->data.tex_create.format,
                                  cmd->data.tex_create.stride_bytes,
                                  cmd->data.tex_create.pixels);
        break;

    case GR_CMD_TEX_UPDATE:
        (void)vs2d_texture_update(stack,
                                  cmd->data.tex_update.tex_id,
                                  cmd->data.tex_update.x,
                                  cmd->data.tex_update.y,
                                  cmd->data.tex_update.w,
                                  cmd->data.tex_update.h,
                                  cmd->data.tex_update.format,
                                  cmd->data.tex_update.stride_bytes,
                                  cmd->data.tex_update.pixels);
        break;

    case GR_CMD_TEX_DESTROY:
        vs2d_texture_destroy(stack, cmd->data.tex_destroy.tex_id);
        break;

    case GR_CMD_PRIMITIVE:
        {
            GR_PrimitiveType prim;
            int filled;
            unsigned long rgba;
            int x0;
            int y0;
            int x1;
            int y1;
            int x2;
            int y2;
            int x3;
            int y3;

            prim = cmd->data.primitive.prim;
            filled = cmd->data.primitive.filled;
            rgba = vs2d_rgba_from_gr_color(cmd->data.primitive.v[0].color);

            vs2d_apply_transform(stack,
                                 cmd->data.primitive.v[0].x,
                                 cmd->data.primitive.v[0].y,
                                 &x0,
                                 &y0);
            vs2d_apply_transform(stack,
                                 cmd->data.primitive.v[1].x,
                                 cmd->data.primitive.v[1].y,
                                 &x1,
                                 &y1);
            vs2d_apply_transform(stack,
                                 cmd->data.primitive.v[2].x,
                                 cmd->data.primitive.v[2].y,
                                 &x2,
                                 &y2);
            vs2d_apply_transform(stack,
                                 cmd->data.primitive.v[3].x,
                                 cmd->data.primitive.v[3].y,
                                 &x3,
                                 &y3);

            switch (prim) {
            case GR_PRIM_POINT:
                (void)vs2d_plot_rgba(stack, x0, y0, rgba);
                break;
            case GR_PRIM_LINE:
                vs2d_draw_line_rgba(stack, x0, y0, x1, y1, rgba);
                break;
            case GR_PRIM_RECT:
                if (filled) {
                    int rx;
                    int ry;
                    int rw;
                    int rh;
                    rx = (x0 < x2) ? x0 : x2;
                    ry = (y0 < y2) ? y0 : y2;
                    rw = vs2d_abs_i(x2 - x0);
                    rh = vs2d_abs_i(y2 - y0);
                    vs2d_fill_rect_rgba(stack, rx, ry, rw, rh, rgba);
                } else {
                    int rx;
                    int ry;
                    int rw;
                    int rh;
                    rx = (x0 < x2) ? x0 : x2;
                    ry = (y0 < y2) ? y0 : y2;
                    rw = vs2d_abs_i(x2 - x0);
                    rh = vs2d_abs_i(y2 - y0);
                    vs2d_draw_line_rgba(stack, rx, ry, rx + rw, ry, rgba);
                    vs2d_draw_line_rgba(stack, rx + rw, ry, rx + rw, ry + rh, rgba);
                    vs2d_draw_line_rgba(stack, rx + rw, ry + rh, rx, ry + rh, rgba);
                    vs2d_draw_line_rgba(stack, rx, ry + rh, rx, ry, rgba);
                }
                break;
            case GR_PRIM_TRI:
                if (filled) {
                    vs2d_fill_triangle_rgba(stack, x0, y0, x1, y1, x2, y2, rgba);
                } else {
                    vs2d_draw_line_rgba(stack, x0, y0, x1, y1, rgba);
                    vs2d_draw_line_rgba(stack, x1, y1, x2, y2, rgba);
                    vs2d_draw_line_rgba(stack, x2, y2, x0, y0, rgba);
                }
                break;
            case GR_PRIM_QUAD:
                if (filled) {
                    vs2d_fill_triangle_rgba(stack, x0, y0, x1, y1, x2, y2, rgba);
                    vs2d_fill_triangle_rgba(stack, x0, y0, x2, y2, x3, y3, rgba);
                } else {
                    vs2d_draw_line_rgba(stack, x0, y0, x1, y1, rgba);
                    vs2d_draw_line_rgba(stack, x1, y1, x2, y2, rgba);
                    vs2d_draw_line_rgba(stack, x2, y2, x3, y3, rgba);
                    vs2d_draw_line_rgba(stack, x3, y3, x0, y0, rgba);
                }
                break;
            case GR_PRIM_CIRCLE:
                {
                    int cx;
                    int cy;
                    int radius;
                    vs2d_apply_transform(stack,
                                         cmd->data.primitive.v[0].x,
                                         cmd->data.primitive.v[0].y,
                                         &cx,
                                         &cy);
                    radius = (int)cmd->data.primitive.v[1].x;
                    vs2d_draw_circle_rgba(stack, cx, cy, radius, filled, rgba);
                }
                break;
            default:
                break;
            }
        }
        break;

    case GR_CMD_POLYGON:
        {
            const GR_Vertex *verts;
            int count;
            int i;
            unsigned long rgba;

            verts = cmd->data.polygon.verts;
            count = cmd->data.polygon.count;
            if (!verts || count < 2) {
                break;
            }

            rgba = vs2d_rgba_from_gr_color(verts[0].color);
            if (count == 2) {
                int ax;
                int ay;
                int bx;
                int by;
                vs2d_apply_transform(stack, verts[0].x, verts[0].y, &ax, &ay);
                vs2d_apply_transform(stack, verts[1].x, verts[1].y, &bx, &by);
                vs2d_draw_line_rgba(stack, ax, ay, bx, by, rgba);
                break;
            }

            for (i = 1; i < count - 1; ++i) {
                int ax;
                int ay;
                int bx;
                int by;
                int cx;
                int cy;
                vs2d_apply_transform(stack, verts[0].x, verts[0].y, &ax, &ay);
                vs2d_apply_transform(stack, verts[i].x, verts[i].y, &bx, &by);
                vs2d_apply_transform(stack, verts[i + 1].x, verts[i + 1].y, &cx, &cy);
                vs2d_fill_triangle_rgba(stack, ax, ay, bx, by, cx, cy, rgba);
            }
        }
        break;

    case GR_CMD_SPRITE:
        vs2d_draw_sprite(stack, cmd);
        break;

    case GR_CMD_SET_LAYER:
        stack->render.current_layer = cmd->data.layer.layer;
        stack->runtime.ignored_layer_commands += 1UL;
        vs2d_set_warning(stack, VS2D_STATUS_WARN_LAYER_IGNORED);
        break;

    case GR_CMD_TEXT:
        stack->runtime.ignored_text_commands += 1UL;
        vs2d_set_warning(stack, VS2D_STATUS_WARN_TEXT_UNSUPPORTED);
        break;

    case GR_CMD_NOP:
    default:
        break;
    }
}

/* ------------------------------------------------------------------------- */
/* GRX surface bound to Rendimental                                          */
/* ------------------------------------------------------------------------- */

static void vs2d_surface_get_size(GRX_Surface *surface, int *out_w, int *out_h)
{
    Ren_Instance *inst;

    if (!surface || !out_w || !out_h) {
        return;
    }

    inst = (Ren_Instance*)surface->user;
    if (!inst) {
        *out_w = 0;
        *out_h = 0;
        return;
    }

    ren_get_client_size(inst, out_w, out_h);
}

static void vs2d_surface_begin_frame(GRX_Surface *surface)
{
    Ren_Instance *inst;

    if (!surface) {
        return;
    }

    inst = (Ren_Instance*)surface->user;
    if (!inst) {
        return;
    }

    ren_begin_frame(inst);
}

static void vs2d_surface_end_frame(GRX_Surface *surface)
{
    Ren_Instance *inst;

    if (!surface) {
        return;
    }

    inst = (Ren_Instance*)surface->user;
    if (!inst) {
        return;
    }

    ren_end_frame(inst);
}

static void vs2d_surface_present(GRX_Surface *surface)
{
    (void)surface;
}

static void vs2d_surface_make_current(GRX_Surface *surface)
{
    (void)surface;
}

static const GRX_SurfaceVTable g_vs2d_surface_vt = {
    vs2d_surface_get_size,
    vs2d_surface_begin_frame,
    vs2d_surface_end_frame,
    vs2d_surface_present,
    vs2d_surface_make_current
};

static int vs2d_grx_attach_internal_pointers(VS2D_Stack *stack)
{
    if (!stack || !stack->backends.grx) {
        return 0;
    }

    return grx_set_internal_handles(stack->backends.grx,
                                    (void*)stack->backends.gr,
                                    (void*)stack->backends.ren,
                                    stack->backends.ren ? ren_get_native_window_handle(stack->backends.ren) : (void*)0) == GRX_OK;
}

/* ------------------------------------------------------------------------- */
/* Public API                                                                */
/* ------------------------------------------------------------------------- */

void vs2d_config_init(VS2D_Config *cfg)
{
    if (!cfg) {
        return;
    }

    cfg->logical_width = 320;
    cfg->logical_height = 180;
    cfg->initial_cmd_capacity = 256;
    cfg->initial_cmd_arena_bytes = 16UL * 1024UL;
    cfg->max_textures = 32;
}

int vs2d_stack_init(VS2D_Stack *stack,
                    const VS2D_Config *cfg,
                    const VS2D_Memory *memory)
{
    VS2D_Config local_cfg;
    Ren_Allocator ren_alloc;
    Ren_InitParams ren_params;
    GRX_Config grx_cfg;
    GRX_Surface grx_surface;
    GR_ContextConfig gr_cfg;
    Ren_Result ren_result;
    GR_Caps caps;
    unsigned short i;

    if (!stack || !memory) {
        return 0;
    }

    if (!memory->gr_memory || !memory->ren_memory || !memory->texture_memory) {
        return 0;
    }

    memset(stack, 0, sizeof(*stack));

    if (cfg) {
        local_cfg = *cfg;
    } else {
        vs2d_config_init(&local_cfg);
    }

    if (local_cfg.logical_width <= 0) local_cfg.logical_width = 320;
    if (local_cfg.logical_height <= 0) local_cfg.logical_height = 180;
    if (local_cfg.initial_cmd_capacity <= 0) local_cfg.initial_cmd_capacity = 256;
    if (local_cfg.initial_cmd_arena_bytes == 0UL) local_cfg.initial_cmd_arena_bytes = 16UL * 1024UL;
    if (local_cfg.max_textures == 0) local_cfg.max_textures = 32;
    if (local_cfg.max_textures > VS2D_TEXTURE_SLOT_CAP) local_cfg.max_textures = VS2D_TEXTURE_SLOT_CAP;

    stack->cfg = local_cfg;
    stack->texture_bank.active_limit = local_cfg.max_textures;
    stack->texture_bank.memory = (unsigned char*)memory->texture_memory;
    stack->texture_bank.capacity = memory->texture_memory_size;

    for (i = 0; i < VS2D_TEXTURE_SLOT_CAP; ++i) {
        img_surface_reset(&stack->texture_bank.slots[i].surface);
    }
    img_surface_reset(&stack->render.target_surface);
    vs2d_reset_state(stack);
    vs2d_reset_frame_status(stack);

    vs2d_arena_init(&stack->memory.gr_arena, memory->gr_memory, memory->gr_memory_size);
    vs2d_arena_init(&stack->memory.ren_arena, memory->ren_memory, memory->ren_memory_size);

    ren_alloc.malloc_fn = vs2d_arena_alloc_adapter;
    ren_alloc.free_fn = vs2d_arena_free_adapter;
    ren_alloc.user = &stack->memory.ren_arena;
    ren__allocator_set(&ren_alloc);

    memset(&ren_params, 0, sizeof(ren_params));
    ren_params.win_backend = REN_WIN_BACKEND_DEFAULT;
    ren_params.gfx_backend = REN_GFX_BACKEND_SOFT_FB;
    ren_params.win_desc.title = "vs2d";
    ren_params.win_desc.width = local_cfg.logical_width;
    ren_params.win_desc.height = local_cfg.logical_height;
    ren_params.win_desc.fullscreen = 0;
    ren_params.gfx_desc.vsync = 0;
    ren_params.gfx_desc.srgb = 0;
    ren_params.gfx_desc.user_data = (void*)0;
    ren_params.gfx_desc.ext = (const void*)0;

    ren_result = ren_create_ex(&ren_params, &stack->backends.ren);
    if (ren_result != REN_OK || !stack->backends.ren) {
        ren__allocator_set((const Ren_Allocator*)0);
        return 0;
    }

    if (!vs2d_refresh_target(stack)) {
        vs2d_stack_shutdown(stack);
        return 0;
    }

    grx_config_init(&grx_cfg);
    grx_cfg.render_mode = GRX_RENDER_MODE_PC;
    grx_cfg.pc_gfx = GRX_PC_GFX_GDI;
    grx_cfg.logical_width = local_cfg.logical_width;
    grx_cfg.logical_height = local_cfg.logical_height;
    grx_cfg.logical_color_format = GRX_COLOR_RGBA_8888;
    grx_cfg.use_gr_apix = 1;
    grx_cfg.use_rendimental = 1;
    grx_cfg.use_hostaile = 0;
    grx_cfg.user_data = (void*)0;
    grx_cfg.user_flags = 0U;

    grx_surface.user = (void*)stack->backends.ren;
    grx_surface.vt = &g_vs2d_surface_vt;

    {
        GRX_Result grx_create_result = grx_create(&grx_cfg, &grx_surface, &stack->backends.grx);
        if (grx_create_result != GRX_OK || !stack->backends.grx) {
            vs2d_stack_shutdown(stack);
            return 0;
        }
    }

    gr_caps_make_framebuffer(&caps);
    caps.supports_textures = 1;
    caps.supports_text = 0;
    caps.supports_scissor = 1;
    caps.supports_alpha = 1;
    caps.supports_additive = 0;
    caps.supports_rotate = 0;
    caps.supports_scale = 0;
    caps.supports_affine = 0;
    caps.max_tex_w = local_cfg.logical_width;
    caps.max_tex_h = local_cfg.logical_height;
    stack->render.caps = caps;

    memset(&gr_cfg, 0, sizeof(gr_cfg));
    gr_cfg.width = (gr_num)local_cfg.logical_width;
    gr_cfg.height = (gr_num)local_cfg.logical_height;
    gr_cfg.submit = vs2d_backend_submit;
    gr_cfg.user_data = (void*)stack;
    gr_cfg.get_caps = vs2d_backend_get_caps;
    gr_cfg.caps = (const GR_Caps*)0;
    gr_cfg.fallback_policy = GR_FALLBACK_AUTO;
    gr_cfg.initial_cmd_capacity = local_cfg.initial_cmd_capacity;
    gr_cfg.initial_arena_capacity = (size_t)local_cfg.initial_cmd_arena_bytes;
    gr_cfg.allocator.user = &stack->memory.gr_arena;
    gr_cfg.allocator.alloc = vs2d_arena_alloc_adapter;
    gr_cfg.allocator.realloc = vs2d_arena_realloc_adapter;
    gr_cfg.allocator.free = vs2d_arena_free_adapter;

    stack->backends.gr = gr_create_context_ex(&gr_cfg);
    if (!stack->backends.gr) {
        vs2d_stack_shutdown(stack);
        return 0;
    }

    if (!vs2d_grx_attach_internal_pointers(stack)) {
        vs2d_stack_shutdown(stack);
        return 0;
    }

    stack->runtime.initialized = 1;
    return 1;
}

void vs2d_stack_shutdown(VS2D_Stack *stack)
{
    if (!stack) {
        return;
    }

    if (stack->backends.grx) {
        (void)grx_set_internal_handles(stack->backends.grx, (void*)0, (void*)0, (void*)0);
    }

    if (stack->backends.gr) {
        gr_destroy_context(stack->backends.gr);
        stack->backends.gr = (GR_Context*)0;
    }

    if (stack->backends.grx) {
        grx_destroy(stack->backends.grx);
        stack->backends.grx = (GRX_Context*)0;
    }

    if (stack->backends.ren) {
        ren_destroy(stack->backends.ren);
        stack->backends.ren = (Ren_Instance*)0;
    }

    ren__allocator_set((const Ren_Allocator*)0);

    vs2d_arena_reset(&stack->memory.gr_arena);
    vs2d_arena_reset(&stack->memory.ren_arena);

    memset(&stack->render.softfb_view, 0, sizeof(stack->render.softfb_view));
    img_surface_reset(&stack->render.target_surface);
    memset(stack->texture_bank.slots, 0, sizeof(stack->texture_bank.slots));
    stack->texture_bank.memory = (unsigned char*)0;
    stack->texture_bank.capacity = 0UL;
    stack->texture_bank.active_limit = 0;
    stack->runtime.initialized = 0;
    vs2d_reset_frame_status(stack);
}

GRX_Result vs2d_stack_begin_frame(VS2D_Stack *stack)
{
    GRX_Result grx_result;

    if (!stack || !stack->runtime.initialized || !stack->backends.grx) {
        return GRX_ERR_NOT_INITIALIZED;
    }

    vs2d_reset_frame_status(stack);
    vs2d_reset_state(stack);

    grx_result = grx_begin_frame(stack->backends.grx);
    if (grx_result != GRX_OK) {
        return grx_result;
    }

    if (!vs2d_refresh_target(stack)) {
        return GRX_ERR_BACKEND_FAILURE;
    }

    return GRX_OK;
}

GRX_Result vs2d_stack_end_frame(VS2D_Stack *stack)
{
    GRX_Result grx_result;

    if (!stack || !stack->runtime.initialized || !stack->backends.grx || !stack->backends.gr) {
        return GRX_ERR_NOT_INITIALIZED;
    }

    gr_present(stack->backends.gr);
    if (stack->runtime.last_error != VS2D_STATUS_OK) {
        return GRX_ERR_BACKEND_FAILURE;
    }

    grx_result = grx_end_frame(stack->backends.grx);
    return grx_result;
}

GRX_Result vs2d_stack_run_frame(VS2D_Stack *stack,
                                VS2D_FrameCallback frame_cb,
                                void *user_data)
{
    GRX_Result grx_result;

    grx_result = vs2d_stack_begin_frame(stack);
    if (grx_result != GRX_OK) {
        return grx_result;
    }

    if (frame_cb) {
        frame_cb(stack, user_data);
    }

    return vs2d_stack_end_frame(stack);
}

GR_Context *vs2d_stack_gr(VS2D_Stack *stack)
{
    return stack ? stack->backends.gr : (GR_Context*)0;
}

GRX_Context *vs2d_stack_grx(VS2D_Stack *stack)
{
    return stack ? stack->backends.grx : (GRX_Context*)0;
}

Ren_Instance *vs2d_stack_ren(VS2D_Stack *stack)
{
    return stack ? stack->backends.ren : (Ren_Instance*)0;
}

IMG_Surface *vs2d_stack_target(VS2D_Stack *stack)
{
    return stack ? &stack->render.target_surface : (IMG_Surface*)0;
}

const Ren_SoftFB_View *vs2d_stack_view(const VS2D_Stack *stack)
{
    return stack ? &stack->render.softfb_view : (const Ren_SoftFB_View*)0;
}

VS2D_Status vs2d_stack_last_error(const VS2D_Stack *stack)
{
    return stack ? stack->runtime.last_error : VS2D_STATUS_ERR_INTERNAL;
}

VS2D_Status vs2d_stack_last_warning(const VS2D_Stack *stack)
{
    return stack ? stack->runtime.last_warning : VS2D_STATUS_ERR_INTERNAL;
}

void vs2d_stack_clear_status(VS2D_Stack *stack)
{
    vs2d_reset_frame_status(stack);
}

const char *vs2d_status_string(VS2D_Status status)
{
    switch (status) {
    case VS2D_STATUS_OK:
        return "VS2D_STATUS_OK";
    case VS2D_STATUS_WARN_LAYER_IGNORED:
        return "VS2D_STATUS_WARN_LAYER_IGNORED";
    case VS2D_STATUS_WARN_TEXT_UNSUPPORTED:
        return "VS2D_STATUS_WARN_TEXT_UNSUPPORTED";
    case VS2D_STATUS_ERR_TARGET_UNAVAILABLE:
        return "VS2D_STATUS_ERR_TARGET_UNAVAILABLE";
    case VS2D_STATUS_ERR_TEXTURE_LIMIT:
        return "VS2D_STATUS_ERR_TEXTURE_LIMIT";
    case VS2D_STATUS_ERR_TEXTURE_FORMAT:
        return "VS2D_STATUS_ERR_TEXTURE_FORMAT";
    case VS2D_STATUS_ERR_TEXTURE_MEMORY:
        return "VS2D_STATUS_ERR_TEXTURE_MEMORY";
    case VS2D_STATUS_ERR_TEXTURE_BIND:
        return "VS2D_STATUS_ERR_TEXTURE_BIND";
    case VS2D_STATUS_ERR_TEXTURE_UPLOAD:
        return "VS2D_STATUS_ERR_TEXTURE_UPLOAD";
    case VS2D_STATUS_ERR_TEXTURE_NOT_FOUND:
        return "VS2D_STATUS_ERR_TEXTURE_NOT_FOUND";
    case VS2D_STATUS_ERR_INTERNAL:
    default:
        return "VS2D_STATUS_ERR_INTERNAL";
    }
}

unsigned short vs2d_stack_texture_limit(const VS2D_Stack *stack)
{
    return stack ? stack->texture_bank.active_limit : 0;
}

unsigned short vs2d_stack_texture_hard_cap(void)
{
    return (unsigned short)VS2D_TEXTURE_SLOT_CAP;
}
