#include "pr_internal.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

typedef struct PR_Viewport {
    int x;
    int y;
    int w;
    int h;
    int src_display_w;
    int src_display_h;
} PR_Viewport;


static int pr_recti_clip_to_target(PR_RectI *rect, const PR_TargetDesc *target)
{
    int x0;
    int y0;
    int x1;
    int y1;

    if (!rect || !target) {
        return 0;
    }

    x0 = rect->x;
    y0 = rect->y;
    x1 = rect->x + rect->w;
    y1 = rect->y + rect->h;

    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (x1 > target->width) {
        x1 = target->width;
    }
    if (y1 > target->height) {
        y1 = target->height;
    }

    if (x0 >= x1 || y0 >= y1) {
        rect->x = 0;
        rect->y = 0;
        rect->w = 0;
        rect->h = 0;
        return 0;
    }

    rect->x = x0;
    rect->y = y0;
    rect->w = x1 - x0;
    rect->h = y1 - y0;
    return 1;
}

static void pr_recti_union_in_place(PR_RectI *dst, const PR_RectI *src)
{
    int x0;
    int y0;
    int x1;
    int y1;

    if (!dst || !src) {
        return;
    }

    x0 = (src->x < dst->x) ? src->x : dst->x;
    y0 = (src->y < dst->y) ? src->y : dst->y;
    x1 = ((src->x + src->w) > (dst->x + dst->w)) ?
         (src->x + src->w) : (dst->x + dst->w);
    y1 = ((src->y + src->h) > (dst->y + dst->h)) ?
         (src->y + src->h) : (dst->y + dst->h);

    dst->x = x0;
    dst->y = y0;
    dst->w = x1 - x0;
    dst->h = y1 - y0;
}

static int pr_recti_touches_or_overlaps(const PR_RectI *a, const PR_RectI *b)
{
    int ax1;
    int ay1;
    int bx1;
    int by1;

    if (!a || !b) {
        return 0;
    }

    ax1 = a->x + a->w;
    ay1 = a->y + a->h;
    bx1 = b->x + b->w;
    by1 = b->y + b->h;

    if (ax1 < b->x || bx1 < a->x) {
        return 0;
    }
    if (ay1 < b->y || by1 < a->y) {
        return 0;
    }
    return 1;
}

static int pr_recti_equals(const PR_RectI *a, const PR_RectI *b)
{
    if (!a || !b) {
        return 0;
    }

    return a->x == b->x &&
           a->y == b->y &&
           a->w == b->w &&
           a->h == b->h;
}

static void pr_recti_make_tile(const PR_Presenter *presenter,
                               int tile_x,
                               int tile_y,
                               PR_RectI *out_rect)
{
    int x;
    int y;
    int w;
    int h;

    if (!presenter || !out_rect || presenter->tile_width <= 0 || presenter->tile_height <= 0) {
        return;
    }

    x = tile_x * presenter->tile_width;
    y = tile_y * presenter->tile_height;
    w = presenter->tile_width;
    h = presenter->tile_height;

    if (x + w > presenter->stage.width) {
        w = presenter->stage.width - x;
    }
    if (y + h > presenter->stage.height) {
        h = presenter->stage.height - y;
    }

    out_rect->x = x;
    out_rect->y = y;
    out_rect->w = w;
    out_rect->h = h;
}

static void pr_presenter_mark_all_tiles_dirty(PR_Presenter *presenter)
{
    int tx;
    int ty;
    int tiles_x;
    int tiles_y;

    if (!presenter) {
        return;
    }

    presenter->dirty_tile_count = 0;

    if (presenter->tile_width <= 0 || presenter->tile_height <= 0) {
        return;
    }

    tiles_x = (presenter->stage.width + presenter->tile_width - 1) / presenter->tile_width;
    tiles_y = (presenter->stage.height + presenter->tile_height - 1) / presenter->tile_height;
    if (tiles_x <= 0 || tiles_y <= 0) {
        return;
    }

    for (ty = 0; ty < tiles_y; ++ty) {
        for (tx = 0; tx < tiles_x; ++tx) {
            PR_RectI tile_rect;

            if (presenter->dirty_tile_count >= PR_MAX_DIRTY_TILES) {
                presenter->dirty_tile_count = 1;
                presenter->dirty_tiles[0].x = 0;
                presenter->dirty_tiles[0].y = 0;
                presenter->dirty_tiles[0].w = presenter->stage.width;
                presenter->dirty_tiles[0].h = presenter->stage.height;
                return;
            }

            pr_recti_make_tile(presenter, tx, ty, &tile_rect);
            presenter->dirty_tiles[presenter->dirty_tile_count++] = tile_rect;
        }
    }
}

static void pr_presenter_add_dirty_tile_rect(PR_Presenter *presenter,
                                             const PR_RectI *tile_rect)
{
    int i;

    if (!presenter || !tile_rect || tile_rect->w <= 0 || tile_rect->h <= 0) {
        return;
    }

    for (i = 0; i < presenter->dirty_tile_count; ++i) {
        if (pr_recti_equals(&presenter->dirty_tiles[i], tile_rect)) {
            return;
        }
    }

    if (presenter->dirty_tile_count >= PR_MAX_DIRTY_TILES) {
        pr_presenter_mark_all_tiles_dirty(presenter);
        return;
    }

    presenter->dirty_tiles[presenter->dirty_tile_count++] = *tile_rect;
}

static void pr_presenter_add_dirty_tiles_for_rect(PR_Presenter *presenter,
                                                  const PR_RectI *rect)
{
    PR_RectI clipped;
    int tx0;
    int ty0;
    int tx1;
    int ty1;
    int tx;
    int ty;

    if (!presenter || !rect || presenter->tile_width <= 0 || presenter->tile_height <= 0) {
        return;
    }

    clipped = *rect;
    if (clipped.w <= 0 || clipped.h <= 0) {
        return;
    }
    if (!pr_recti_clip_to_target(&clipped, &presenter->stage)) {
        return;
    }

    if (clipped.x == 0 && clipped.y == 0 &&
        clipped.w == presenter->stage.width &&
        clipped.h == presenter->stage.height) {
        pr_presenter_mark_all_tiles_dirty(presenter);
        return;
    }

    tx0 = clipped.x / presenter->tile_width;
    ty0 = clipped.y / presenter->tile_height;
    tx1 = (clipped.x + clipped.w - 1) / presenter->tile_width;
    ty1 = (clipped.y + clipped.h - 1) / presenter->tile_height;

    for (ty = ty0; ty <= ty1; ++ty) {
        for (tx = tx0; tx <= tx1; ++tx) {
            PR_RectI tile_rect;

            pr_recti_make_tile(presenter, tx, ty, &tile_rect);
            pr_presenter_add_dirty_tile_rect(presenter, &tile_rect);
        }
    }
}

static void pr_presenter_rebuild_dirty_tiles(PR_Presenter *presenter)
{
    int i;

    if (!presenter) {
        return;
    }

    presenter->dirty_tile_count = 0;
    if (!presenter->dirty_valid) {
        return;
    }

    for (i = 0; i < presenter->dirty_count; ++i) {
        pr_presenter_add_dirty_tiles_for_rect(presenter, &presenter->dirty_rects[i]);
    }
}

static size_t pr_presenter_dirty_tile_area(const PR_Presenter *presenter)
{
    size_t area;
    int i;

    if (!presenter) {
        return 0u;
    }

    area = 0u;
    for (i = 0; i < presenter->dirty_tile_count; ++i) {
        area += (size_t)presenter->dirty_tiles[i].w * (size_t)presenter->dirty_tiles[i].h;
    }
    return area;
}

static int pr_presenter_should_present_tiles(const PR_Presenter *presenter)
{
    size_t full_area;
    size_t dirty_tile_area;

    if (!presenter || presenter->dirty_tile_count <= 0) {
        return 0;
    }

    full_area = (size_t)presenter->stage.width * (size_t)presenter->stage.height;
    dirty_tile_area = pr_presenter_dirty_tile_area(presenter);

    return dirty_tile_area < full_area ? 1 : 0;
}

void pr_presenter_clear_dirty(PR_Presenter *presenter)
{
    if (!presenter) {
        return;
    }

    presenter->dirty_rect.x = 0;
    presenter->dirty_rect.y = 0;
    presenter->dirty_rect.w = 0;
    presenter->dirty_rect.h = 0;
    presenter->dirty_valid = 0;
    presenter->dirty_count = 0;
    presenter->dirty_tile_count = 0;
}

void pr_presenter_add_dirty_rect(PR_Presenter *presenter, const PR_RectI *rect)
{
    PR_RectI clipped;
    PR_RectI candidate;
    int i;

    if (!presenter || !rect) {
        return;
    }

    clipped = *rect;
    if (clipped.w <= 0 || clipped.h <= 0) {
        return;
    }
    if (!pr_recti_clip_to_target(&clipped, &presenter->stage)) {
        return;
    }

    pr_presenter_add_dirty_tiles_for_rect(presenter, &clipped);

    if (!presenter->dirty_valid) {
        presenter->dirty_rect = clipped;
        presenter->dirty_rects[0] = clipped;
        presenter->dirty_valid = 1;
        presenter->dirty_count = 1;
        return;
    }

    pr_recti_union_in_place(&presenter->dirty_rect, &clipped);

    candidate = clipped;
    i = 0;
    while (i < presenter->dirty_count) {
        if (pr_recti_touches_or_overlaps(&presenter->dirty_rects[i], &candidate)) {
            pr_recti_union_in_place(&candidate, &presenter->dirty_rects[i]);
            presenter->dirty_count -= 1;
            if (i < presenter->dirty_count) {
                presenter->dirty_rects[i] = presenter->dirty_rects[presenter->dirty_count];
                continue;
            }
        }
        i += 1;
    }

    if (presenter->dirty_count < PR_MAX_DIRTY_RECTS) {
        presenter->dirty_rects[presenter->dirty_count] = candidate;
        presenter->dirty_count += 1;
    } else {
        presenter->dirty_rects[0] = presenter->dirty_rect;
        presenter->dirty_count = 1;
    }
}

void pr_presenter_add_dirty_box(PR_Presenter *presenter,
                                int x,
                                int y,
                                int w,
                                int h)
{
    PR_RectI rect;

    rect.x = x;
    rect.y = y;
    rect.w = w;
    rect.h = h;
    pr_presenter_add_dirty_rect(presenter, &rect);
}


static void pr_fill_backend_caps(PR_BackendKind kind, PR_BackendCaps *caps)
{
    if (!caps) {
        return;
    }

    memset(caps, 0, sizeof(*caps));

    switch (kind) {
        case PR_BACKEND_NULL:
            caps->cpu_present = 1;
            caps->multi_instance = 1;
            break;

        case PR_BACKEND_MEMORY:
            caps->cpu_present = 1;
            caps->multi_instance = 1;
            caps->dirty_rect_present = 1;
            break;

        case PR_BACKEND_WIN32_GDI:
            caps->cpu_present = 1;
            caps->native_window = 1;
            caps->multi_instance = 1;
            caps->fixed_function_only = 1;
            break;

        case PR_BACKEND_WIN32_GL:
            caps->native_window = 1;
            caps->gpu_texture_upload = 1;
            caps->multi_instance = 1;
            caps->fixed_function_only = 1;
            break;

        case PR_BACKEND_WIN32_DX9:
            caps->native_window = 1;
            caps->gpu_texture_upload = 1;
            caps->multi_instance = 1;
            caps->fixed_function_only = 1;
            break;

        case PR_BACKEND_WIN32_D3D11:
            caps->native_window = 1;
            caps->gpu_texture_upload = 1;
            caps->vsync_control = 1;
            caps->multi_instance = 1;
            caps->shader_postfx_ready = 1;
            caps->dirty_rect_present = 1;
            break;

        case PR_BACKEND_VULKAN:
            caps->native_window = 1;
            caps->gpu_texture_upload = 1;
            caps->vsync_control = 1;
            caps->multi_instance = 1;
            caps->shader_postfx_ready = 1;
            break;

        default:
            break;
    }
}

static int pr_backend_is_compiled_internal(PR_BackendKind kind)
{
#if defined(_WIN32)
    switch (kind) {
        case PR_BACKEND_NULL:
        case PR_BACKEND_MEMORY:
        case PR_BACKEND_WIN32_GDI:
        case PR_BACKEND_WIN32_GL:
        case PR_BACKEND_WIN32_DX9:
        case PR_BACKEND_WIN32_D3D11:
            return 1;

        case PR_BACKEND_VULKAN:
        default:
            return 0;
    }
#else
    switch (kind) {
        case PR_BACKEND_NULL:
        case PR_BACKEND_MEMORY:
            return 1;

        default:
            return 0;
    }
#endif
}

static int pr_backend_is_available_internal(PR_BackendKind kind)
{
    return pr_backend_is_compiled_internal(kind);
}

static int pr_backend_is_experimental_internal(PR_BackendKind kind)
{
    return (kind == PR_BACKEND_WIN32_DX9 || kind == PR_BACKEND_VULKAN) ? 1 : 0;
}

static int pr_backend_requires_compat_profile_internal(PR_BackendKind kind)
{
    return (kind == PR_BACKEND_WIN32_GL) ? 1 : 0;
}

static int pr_backend_requires_device_reset_internal(PR_BackendKind kind)
{
    return (kind == PR_BACKEND_WIN32_DX9) ? 1 : 0;
}

static int pr_multiply_size(size_t a, size_t b, size_t *out_value)
{
    size_t max_value;

    if (!out_value) {
        return -1;
    }

    max_value = (size_t)-1;
    if (a != 0u && b > (max_value / a)) {
        return -1;
    }

    *out_value = a * b;
    return 0;
}

int pr_pixel_format_bytes(PR_PixelFormat format)
{
    switch (format) {
        case PR_PIXEL_XRGB8888:
        case PR_PIXEL_ARGB8888:
            return 4;

        case PR_PIXEL_RGB565:
            return 2;

        case PR_PIXEL_A8:
            return 1;

        default:
            break;
    }

    return 0;
}

static int pr_validate_pixel_buffer(int width,
                                    int height,
                                    int stride_bytes,
                                    PR_PixelFormat format)
{
    int bytes_per_pixel;
    size_t min_stride;

    bytes_per_pixel = pr_pixel_format_bytes(format);
    if (bytes_per_pixel == 0 || width <= 0 || height <= 0 || stride_bytes <= 0) {
        return -1;
    }

    if (pr_multiply_size((size_t)width, (size_t)bytes_per_pixel, &min_stride) != 0) {
        return -1;
    }
    if ((size_t)stride_bytes < min_stride) {
        return -1;
    }

    return 0;
}

int pr_validate_frame_desc(const PR_FrameDesc *frame)
{
    if (!frame || !frame->pixels) {
        return -1;
    }

    return pr_validate_pixel_buffer(frame->width,
                                    frame->height,
                                    frame->stride_bytes,
                                    frame->format);
}

int pr_validate_target_desc(const PR_TargetDesc *target)
{
    if (!target || !target->pixels) {
        return -1;
    }

    return pr_validate_pixel_buffer(target->width,
                                    target->height,
                                    target->stride_bytes,
                                    target->format);
}

void pr_sanitize_output_policy(PR_OutputPolicy *policy)
{
    if (!policy) {
        return;
    }

    switch (policy->scale_mode) {
        case PR_SCALE_STRETCH:
        case PR_SCALE_FIT:
        case PR_SCALE_FILL:
        case PR_SCALE_INTEGER:
        case PR_SCALE_CENTER:
            break;

        default:
            policy->scale_mode = PR_SCALE_FIT;
            break;
    }

    switch (policy->filter_mode) {
        case PR_FILTER_NEAREST:
        case PR_FILTER_BILINEAR:
            break;

        default:
            policy->filter_mode = PR_FILTER_NEAREST;
            break;
    }

    switch (policy->present_sampler) {
        case PR_SAMPLER_FROM_FILTER:
        case PR_SAMPLER_NEAREST:
        case PR_SAMPLER_LINEAR:
            break;

        default:
            policy->present_sampler = PR_SAMPLER_FROM_FILTER;
            break;
    }

    policy->rotation_quadrants &= 3;
    policy->flip_x = policy->flip_x ? 1 : 0;
    policy->flip_y = policy->flip_y ? 1 : 0;
    policy->allow_source_alpha = policy->allow_source_alpha ? 1 : 0;
}

static void pr_sanitize_postfx_desc(PR_PostFXDesc *postfx)
{
    if (!postfx) {
        return;
    }

    postfx->enabled = postfx->enabled ? 1 : 0;
    postfx->brightness = pr_fixed_clamp(postfx->brightness,
                                        (pr_fixed)(-PR_FIXED_ONE),
                                        PR_FIXED_ONE);
    postfx->contrast = pr_fixed_clamp(postfx->contrast,
                                      0,
                                      (pr_fixed)(PR_FIXED_ONE * 4));
    postfx->saturation = pr_fixed_clamp(postfx->saturation,
                                        0,
                                        (pr_fixed)(PR_FIXED_ONE * 4));
    postfx->scanline_strength = pr_fixed_clamp(postfx->scanline_strength,
                                               0,
                                               PR_FIXED_ONE);
}

static int pr_backend_matches_surface(PR_BackendKind kind, const PR_NativeSurface *surface)
{
    if (!surface) {
        return 0;
    }

    switch (kind) {
        case PR_BACKEND_NULL:
            return 1;

        case PR_BACKEND_MEMORY:
            return surface->platform == PR_PLATFORM_MEMORY;

        case PR_BACKEND_WIN32_GDI:
        case PR_BACKEND_WIN32_GL:
        case PR_BACKEND_WIN32_DX9:
        case PR_BACKEND_WIN32_D3D11:
            return surface->platform == PR_PLATFORM_WIN32;

        case PR_BACKEND_VULKAN:
            return surface->platform == PR_PLATFORM_WIN32 ||
                   surface->platform == PR_PLATFORM_X11 ||
                   surface->platform == PR_PLATFORM_WAYLAND ||
                   surface->platform == PR_PLATFORM_COCOA ||
                   surface->platform == PR_PLATFORM_ANDROID;

        default:
            break;
    }

    return 0;
}

static int pr_validate_native_surface(PR_BackendKind backend_kind, const PR_NativeSurface *surface)
{
    PR_TargetDesc target;

    if (!surface) {
        return -1;
    }

    if (backend_kind == PR_BACKEND_NULL && surface->platform == PR_PLATFORM_NONE) {
        return 0;
    }

    switch (surface->platform) {
        case PR_PLATFORM_NONE:
            return (backend_kind == PR_BACKEND_NULL) ? 0 : -1;

        case PR_PLATFORM_MEMORY:
            target.pixels = surface->handle.memory.pixels;
            target.width = surface->handle.memory.width;
            target.height = surface->handle.memory.height;
            target.stride_bytes = surface->handle.memory.stride_bytes;
            target.format = surface->handle.memory.format;
            return pr_validate_target_desc(&target);

        case PR_PLATFORM_WIN32:
            return surface->handle.win32.hwnd ? 0 : -1;

        case PR_PLATFORM_X11:
            if (!surface->handle.x11.display) {
                return -1;
            }
            return (surface->handle.x11.window != 0ul) ? 0 : -1;

        case PR_PLATFORM_WAYLAND:
            return (surface->handle.wayland.display &&
                    surface->handle.wayland.surface) ? 0 : -1;

        case PR_PLATFORM_COCOA:
            return (surface->handle.cocoa.ns_view ||
                    surface->handle.cocoa.ns_window) ? 0 : -1;

        case PR_PLATFORM_ANDROID:
            return surface->handle.android.native_window ? 0 : -1;

        default:
            break;
    }

    return -1;
}

static pr_u32 pr_read_argb32_word(const void *row, int x)
{
    pr_u32 value;
    const pr_u8 *base;

    base = (const pr_u8 *)row;
    memcpy(&value, base + ((size_t)x * 4u), sizeof(value));
    return value;
}

static void pr_write_argb32_word(void *row, int x, pr_u32 value)
{
    pr_u8 *base;

    base = (pr_u8 *)row;
    memcpy(base + ((size_t)x * 4u), &value, sizeof(value));
}

static pr_u16 pr_read_u16_word(const void *row, int x)
{
    pr_u16 value;
    const pr_u8 *base;

    base = (const pr_u8 *)row;
    memcpy(&value, base + ((size_t)x * 2u), sizeof(value));
    return value;
}

static void pr_write_u16_word(void *row, int x, pr_u16 value)
{
    pr_u8 *base;

    base = (pr_u8 *)row;
    memcpy(base + ((size_t)x * 2u), &value, sizeof(value));
}

pr_u32 pr_pack_argb(pr_u8 a, pr_u8 r, pr_u8 g, pr_u8 b)
{
    return (((pr_u32)a) << 24) |
           (((pr_u32)r) << 16) |
           (((pr_u32)g) << 8) |
           ((pr_u32)b);
}

pr_u8 pr_color_a(pr_u32 color)
{
    return (pr_u8)((color >> 24) & 0xFFu);
}

pr_u8 pr_color_r(pr_u32 color)
{
    return (pr_u8)((color >> 16) & 0xFFu);
}

pr_u8 pr_color_g(pr_u32 color)
{
    return (pr_u8)((color >> 8) & 0xFFu);
}

pr_u8 pr_color_b(pr_u32 color)
{
    return (pr_u8)(color & 0xFFu);
}

static pr_u8 pr_unpremultiply_channel(pr_u32 value, pr_u32 alpha)
{
    if (alpha == 0u) {
        return 0u;
    }

    if (value >= alpha * 255u) {
        return 255u;
    }

    return (pr_u8)((value + (alpha / 2u)) / alpha);
}

pr_u32 pr_modulate_color(pr_u32 src, pr_u32 modulate)
{
    pr_u32 a;
    pr_u32 r;
    pr_u32 g;
    pr_u32 b;

    a = ((pr_u32)pr_color_a(src) * (pr_u32)pr_color_a(modulate) + 127u) / 255u;
    r = ((pr_u32)pr_color_r(src) * (pr_u32)pr_color_r(modulate) + 127u) / 255u;
    g = ((pr_u32)pr_color_g(src) * (pr_u32)pr_color_g(modulate) + 127u) / 255u;
    b = ((pr_u32)pr_color_b(src) * (pr_u32)pr_color_b(modulate) + 127u) / 255u;

    return pr_pack_argb((pr_u8)a, (pr_u8)r, (pr_u8)g, (pr_u8)b);
}

pr_u32 pr_blend_over(pr_u32 dst, pr_u32 src)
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

    src_a = (pr_u32)pr_color_a(src);
    if (src_a == 0u) {
        return dst;
    }

    dst_a = (pr_u32)pr_color_a(dst);
    inv_src_a = 255u - src_a;

    src_rp = (pr_u32)pr_color_r(src) * src_a;
    src_gp = (pr_u32)pr_color_g(src) * src_a;
    src_bp = (pr_u32)pr_color_b(src) * src_a;

    dst_rp = (pr_u32)pr_color_r(dst) * dst_a;
    dst_gp = (pr_u32)pr_color_g(dst) * dst_a;
    dst_bp = (pr_u32)pr_color_b(dst) * dst_a;

    out_a = src_a + ((dst_a * inv_src_a + 127u) / 255u);
    out_rp = src_rp + ((dst_rp * inv_src_a + 127u) / 255u);
    out_gp = src_gp + ((dst_gp * inv_src_a + 127u) / 255u);
    out_bp = src_bp + ((dst_bp * inv_src_a + 127u) / 255u);

    if (out_a == 0u) {
        return 0u;
    }

    out_r = pr_unpremultiply_channel(out_rp, out_a);
    out_g = pr_unpremultiply_channel(out_gp, out_a);
    out_b = pr_unpremultiply_channel(out_bp, out_a);

    return pr_pack_argb((pr_u8)out_a, out_r, out_g, out_b);
}

static pr_u32 pr_rgb565_to_argb(pr_u16 value)
{
    pr_u32 r;
    pr_u32 g;
    pr_u32 b;

    r = (pr_u32)((value >> 11) & 0x1Fu);
    g = (pr_u32)((value >> 5) & 0x3Fu);
    b = (pr_u32)(value & 0x1Fu);

    r = (r << 3) | (r >> 2);
    g = (g << 2) | (g >> 4);
    b = (b << 3) | (b >> 2);

    return pr_pack_argb(255u, (pr_u8)r, (pr_u8)g, (pr_u8)b);
}

static pr_u16 pr_argb_to_rgb565(pr_u32 color)
{
    pr_u16 r;
    pr_u16 g;
    pr_u16 b;

    r = (pr_u16)(pr_color_r(color) >> 3);
    g = (pr_u16)(pr_color_g(color) >> 2);
    b = (pr_u16)(pr_color_b(color) >> 3);

    return (pr_u16)((r << 11) | (g << 5) | b);
}

static pr_u32 pr_read_frame_pixel_unchecked(const PR_FrameDesc *frame, int x, int y)
{
    const pr_u8 *row;

    row = ((const pr_u8 *)frame->pixels) + ((size_t)y * (size_t)frame->stride_bytes);

    switch (frame->format) {
        case PR_PIXEL_XRGB8888:
            return (pr_read_argb32_word(row, x) & 0x00FFFFFFu) | 0xFF000000u;

        case PR_PIXEL_ARGB8888:
            return pr_read_argb32_word(row, x);

        case PR_PIXEL_RGB565:
            return pr_rgb565_to_argb(pr_read_u16_word(row, x));

        case PR_PIXEL_A8:
            return pr_pack_argb(row[x], 255u, 255u, 255u);

        default:
            break;
    }

    return 0xFF000000u;
}

int pr_read_pixel(const PR_FrameDesc *frame, int x, int y, pr_u32 *out_color)
{
    if (!out_color) {
        return -1;
    }
    if (pr_validate_frame_desc(frame) != 0) {
        return -1;
    }
    if (x < 0 || y < 0 || x >= frame->width || y >= frame->height) {
        return -1;
    }

    *out_color = pr_read_frame_pixel_unchecked(frame, x, y);
    return 0;
}

static pr_u32 pr_read_target_pixel(const PR_TargetDesc *target, int x, int y)
{
    const pr_u8 *row;

    row = ((const pr_u8 *)target->pixels) + ((size_t)y * (size_t)target->stride_bytes);

    switch (target->format) {
        case PR_PIXEL_ARGB8888:
            return pr_read_argb32_word(row, x);

        case PR_PIXEL_XRGB8888:
            return (pr_read_argb32_word(row, x) & 0x00FFFFFFu) | 0xFF000000u;

        case PR_PIXEL_RGB565:
            return pr_rgb565_to_argb(pr_read_u16_word(row, x));

        case PR_PIXEL_A8:
            return pr_pack_argb(row[x], 255u, 255u, 255u);

        default:
            break;
    }

    return 0xFF000000u;
}

static void pr_write_target_pixel(PR_TargetDesc *target, int x, int y, pr_u32 color)
{
    pr_u8 *row;

    row = ((pr_u8 *)target->pixels) + ((size_t)y * (size_t)target->stride_bytes);

    switch (target->format) {
        case PR_PIXEL_ARGB8888:
            pr_write_argb32_word(row, x, color);
            break;

        case PR_PIXEL_XRGB8888:
            pr_write_argb32_word(row, x, color & 0x00FFFFFFu);
            break;

        case PR_PIXEL_RGB565:
            pr_write_u16_word(row, x, pr_argb_to_rgb565(color));
            break;

        case PR_PIXEL_A8:
            row[x] = pr_color_a(color);
            break;

        default:
            break;
    }
}

static int pr_stage_write_blended(PR_TargetDesc *target, int x, int y, pr_u32 color)
{
    pr_u32 dst;
    pr_u32 out;

    if (!target || !target->pixels) {
        return -1;
    }
    if (target->format != PR_PIXEL_ARGB8888) {
        return -1;
    }
    if (x < 0 || y < 0 || x >= target->width || y >= target->height) {
        return -1;
    }

    dst = pr_read_target_pixel(target, x, y);
    out = pr_blend_over(dst, color);
    pr_write_target_pixel(target, x, y, out);
    return 0;
}

static void pr_fill_argb32_row(pr_u8 *row, int count, pr_u32 color)
{
    int x;

    for (x = 0; x < count; ++x) {
        pr_write_argb32_word(row, x, color);
    }
}

static void pr_stage_fill(PR_TargetDesc *target, pr_u32 color)
{
    int y;
    int x;

    if (!target || !target->pixels) {
        return;
    }

    if (target->format == PR_PIXEL_ARGB8888 && target->width > 0 && target->height > 0) {
        pr_u8 *first_row;
        size_t row_bytes;

        first_row = (pr_u8 *)target->pixels;
        row_bytes = (size_t)target->width * 4u;
        pr_fill_argb32_row(first_row, target->width, color);
        for (y = 1; y < target->height; ++y) {
            pr_u8 *row;

            row = ((pr_u8 *)target->pixels) + ((size_t)y * (size_t)target->stride_bytes);
            memcpy(row, first_row, row_bytes);
        }
        return;
    }

    for (y = 0; y < target->height; ++y) {
        pr_u8 *row;

        row = ((pr_u8 *)target->pixels) + ((size_t)y * (size_t)target->stride_bytes);
        if (target->format == PR_PIXEL_ARGB8888) {
            for (x = 0; x < target->width; ++x) {
                pr_write_argb32_word(row, x, color);
            }
        } else {
            for (x = 0; x < target->width; ++x) {
                pr_write_target_pixel(target, x, y, color);
            }
        }
    }
}

static int pr_postfx_desc_is_identity(const PR_PostFXDesc *postfx)
{
    if (!postfx || !postfx->enabled) {
        return 1;
    }

    return postfx->brightness == 0 &&
           postfx->contrast == PR_FIXED_ONE &&
           postfx->saturation == PR_FIXED_ONE &&
           postfx->scanline_strength == 0 &&
           postfx->tint_color == 0xFFFFFFFFu;
}

static int pr_clamp_byte_int(int value)
{
    if (value < 0) {
        return 0;
    }
    if (value > 255) {
        return 255;
    }
    return value;
}

static pr_u32 pr_apply_postfx_color(pr_u32 color,
                                    const PR_PostFXDesc *postfx,
                                    int y)
{
    int a;
    int r;
    int g;
    int b;
    int gray;
    int bias;
    int tint_r;
    int tint_g;
    int tint_b;

    if (pr_postfx_desc_is_identity(postfx)) {
        return color;
    }

    a = (int)pr_color_a(color);
    r = (int)pr_color_r(color);
    g = (int)pr_color_g(color);
    b = (int)pr_color_b(color);

    tint_r = (int)pr_color_r(postfx->tint_color);
    tint_g = (int)pr_color_g(postfx->tint_color);
    tint_b = (int)pr_color_b(postfx->tint_color);
    r = (r * tint_r + 127) / 255;
    g = (g * tint_g + 127) / 255;
    b = (b * tint_b + 127) / 255;

    bias = (int)(((pr_i32)postfx->brightness * 255 +
                  ((postfx->brightness >= 0) ? PR_FIXED_HALF : -PR_FIXED_HALF)) >>
                 PR_FIXED_SHIFT);
    r = r + bias;
    g = g + bias;
    b = b + bias;

    r = 128 + (int)((((pr_i32)(r - 128)) * postfx->contrast + PR_FIXED_HALF) >> PR_FIXED_SHIFT);
    g = 128 + (int)((((pr_i32)(g - 128)) * postfx->contrast + PR_FIXED_HALF) >> PR_FIXED_SHIFT);
    b = 128 + (int)((((pr_i32)(b - 128)) * postfx->contrast + PR_FIXED_HALF) >> PR_FIXED_SHIFT);

    gray = (77 * r + 150 * g + 29 * b + 128) >> 8;
    r = gray + (int)((((pr_i32)(r - gray)) * postfx->saturation + PR_FIXED_HALF) >> PR_FIXED_SHIFT);
    g = gray + (int)((((pr_i32)(g - gray)) * postfx->saturation + PR_FIXED_HALF) >> PR_FIXED_SHIFT);
    b = gray + (int)((((pr_i32)(b - gray)) * postfx->saturation + PR_FIXED_HALF) >> PR_FIXED_SHIFT);

    if ((y & 1) != 0 && postfx->scanline_strength > 0) {
        pr_fixed factor;

        factor = (pr_fixed)(PR_FIXED_ONE - postfx->scanline_strength);
        r = (int)((((pr_i32)r) * factor + PR_FIXED_HALF) >> PR_FIXED_SHIFT);
        g = (int)((((pr_i32)g) * factor + PR_FIXED_HALF) >> PR_FIXED_SHIFT);
        b = (int)((((pr_i32)b) * factor + PR_FIXED_HALF) >> PR_FIXED_SHIFT);
    }

    r = pr_clamp_byte_int(r);
    g = pr_clamp_byte_int(g);
    b = pr_clamp_byte_int(b);

    return pr_pack_argb((pr_u8)a, (pr_u8)r, (pr_u8)g, (pr_u8)b);
}

int pr_copy_stage_to_target_region(const PR_TargetDesc *src_stage,
                                  PR_TargetDesc *dst_target,
                                  const PR_RectI *region)
{
    PR_RectI rect;
    int x;
    int y;
    int x0;
    int y0;
    int x1;
    int y1;
    int w;
    int h;

    if (pr_validate_target_desc(src_stage) != 0 || pr_validate_target_desc(dst_target) != 0) {
        return -1;
    }

    if (region) {
        rect = *region;
    } else {
        rect.x = 0;
        rect.y = 0;
        rect.w = src_stage->width;
        rect.h = src_stage->height;
    }

    if (rect.w <= 0 || rect.h <= 0) {
        return 0;
    }

    x0 = rect.x;
    y0 = rect.y;
    x1 = rect.x + rect.w;
    y1 = rect.y + rect.h;

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > src_stage->width) x1 = src_stage->width;
    if (y1 > src_stage->height) y1 = src_stage->height;
    if (x1 > dst_target->width) x1 = dst_target->width;
    if (y1 > dst_target->height) y1 = dst_target->height;

    if (x0 >= x1 || y0 >= y1) {
        return 0;
    }

    w = x1 - x0;
    h = y1 - y0;

    if (src_stage->format == PR_PIXEL_ARGB8888 &&
        dst_target->format == PR_PIXEL_ARGB8888) {
        for (y = 0; y < h; ++y) {
            const pr_u8 *src_row;
            pr_u8 *dst_row;

            src_row = ((const pr_u8 *)src_stage->pixels) +
                      (size_t)(y0 + y) * (size_t)src_stage->stride_bytes +
                      (size_t)x0 * 4u;
            dst_row = ((pr_u8 *)dst_target->pixels) +
                      (size_t)(y0 + y) * (size_t)dst_target->stride_bytes +
                      (size_t)x0 * 4u;
            memcpy(dst_row, src_row, (size_t)w * 4u);
        }
        return 0;
    }

    if (src_stage->format == PR_PIXEL_ARGB8888 &&
        dst_target->format == PR_PIXEL_XRGB8888) {
        for (y = 0; y < h; ++y) {
            const pr_u8 *src_row;
            pr_u8 *dst_row;
            int xx;

            src_row = ((const pr_u8 *)src_stage->pixels) +
                      (size_t)(y0 + y) * (size_t)src_stage->stride_bytes +
                      (size_t)x0 * 4u;
            dst_row = ((pr_u8 *)dst_target->pixels) +
                      (size_t)(y0 + y) * (size_t)dst_target->stride_bytes +
                      (size_t)x0 * 4u;
            for (xx = 0; xx < w; ++xx) {
                pr_u32 color;

                color = pr_read_argb32_word(src_row, xx) & 0x00FFFFFFu;
                pr_write_argb32_word(dst_row, xx, color);
            }
        }
        return 0;
    }

    for (y = y0; y < y1; ++y) {
        for (x = x0; x < x1; ++x) {
            pr_u32 color;

            color = pr_read_target_pixel(src_stage, x, y);
            pr_write_target_pixel(dst_target, x, y, color);
        }
    }

    return 0;
}

int pr_copy_stage_to_target(const PR_TargetDesc *src_stage, PR_TargetDesc *dst_target)
{
    return pr_copy_stage_to_target_region(src_stage, dst_target, (const PR_RectI *)0);
}

int pr_copy_stage_to_target_postfx_region(const PR_TargetDesc *src_stage,
                                          PR_TargetDesc *dst_target,
                                          const PR_RectI *region,
                                          const PR_PostFXDesc *postfx)
{
    PR_RectI rect;
    int x;
    int y;
    int x0;
    int y0;
    int x1;
    int y1;

    if (pr_postfx_desc_is_identity(postfx)) {
        return pr_copy_stage_to_target_region(src_stage, dst_target, region);
    }
    if (pr_validate_target_desc(src_stage) != 0 || pr_validate_target_desc(dst_target) != 0) {
        return -1;
    }

    if (region) {
        rect = *region;
    } else {
        rect.x = 0;
        rect.y = 0;
        rect.w = src_stage->width;
        rect.h = src_stage->height;
    }

    x0 = rect.x;
    y0 = rect.y;
    x1 = rect.x + rect.w;
    y1 = rect.y + rect.h;

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > src_stage->width) x1 = src_stage->width;
    if (y1 > src_stage->height) y1 = src_stage->height;
    if (x1 > dst_target->width) x1 = dst_target->width;
    if (y1 > dst_target->height) y1 = dst_target->height;
    if (x0 >= x1 || y0 >= y1) {
        return 0;
    }

    for (y = y0; y < y1; ++y) {
        for (x = x0; x < x1; ++x) {
            pr_u32 color;

            color = pr_read_target_pixel(src_stage, x, y);
            color = pr_apply_postfx_color(color, postfx, y);
            pr_write_target_pixel(dst_target, x, y, color);
        }
    }

    return 0;
}

void pr_output_policy_default(PR_OutputPolicy *policy)
{
    if (!policy) {
        return;
    }

    policy->scale_mode = PR_SCALE_FIT;
    policy->filter_mode = PR_FILTER_NEAREST;
    policy->clear_color = 0xFF000000u;
    policy->rotation_quadrants = 0;
    policy->flip_x = 0;
    policy->flip_y = 0;
    policy->allow_source_alpha = 1;
    policy->present_sampler = PR_SAMPLER_FROM_FILTER;
}

void pr_postfx_desc_default(PR_PostFXDesc *postfx)
{
    if (!postfx) {
        return;
    }

    postfx->enabled = 0;
    postfx->brightness = 0;
    postfx->contrast = PR_FIXED_ONE;
    postfx->saturation = PR_FIXED_ONE;
    postfx->scanline_strength = 0;
    postfx->tint_color = 0xFFFFFFFFu;
}

const char *pr_backend_name(PR_BackendKind kind)
{
    switch (kind) {
        case PR_BACKEND_NULL:      return "null";
        case PR_BACKEND_MEMORY:    return "memory";
        case PR_BACKEND_WIN32_GDI: return "win32-gdi";
        case PR_BACKEND_WIN32_GL:  return "win32-opengl-legacy";
        case PR_BACKEND_WIN32_DX9:   return "win32-dx9";
        case PR_BACKEND_WIN32_D3D11: return "win32-d3d11";
        case PR_BACKEND_VULKAN:     return "vulkan-scaffold";
        default:                   break;
    }

    return "unknown";
}

const char *pr_result_string(int result)
{
    switch (result) {
        case PR_OK:
            return "ok";

        case PR_ERR_INVALID_ARG:
            return "invalid argument";

        case PR_ERR_UNSUPPORTED:
            return "unsupported";

        case PR_ERR_OOM:
            return "out of memory";

        case PR_ERR_PLATFORM:
            return "platform mismatch";

        case PR_ERR_STATE:
            return "invalid state";

        case PR_ERR_DEVICE_LOST:
            return "device lost";

        case PR_ERR_NOT_READY:
            return "not ready";

        case PR_ERR_PRESENT_FAILED:
            return "present failed";

        default:
            break;
    }

    return "unknown error";
}

int pr_backend_is_compiled(PR_BackendKind kind)
{
    return pr_backend_is_compiled_internal(kind);
}

int pr_backend_is_supported(PR_BackendKind kind, const PR_NativeSurface *surface)
{
    if (!surface) {
        return 0;
    }
    if (!pr_backend_matches_surface(kind, surface)) {
        return 0;
    }

    return pr_validate_native_surface(kind, surface) == 0 ? 1 : 0;
}

int pr_backend_probe(PR_BackendKind kind,
                     const PR_NativeSurface *surface,
                     PR_BackendInfo *out_info)
{
    PR_BackendInfo info;

    if (!out_info) {
        return PR_ERR_INVALID_ARG;
    }

    memset(&info, 0, sizeof(info));
    pr_fill_backend_caps(kind, &info.caps);
    info.compiled = pr_backend_is_compiled_internal(kind);
    info.available = pr_backend_is_available_internal(kind);
    info.experimental = pr_backend_is_experimental_internal(kind);
    info.requires_compat_profile = pr_backend_requires_compat_profile_internal(kind);
    info.requires_device_reset = pr_backend_requires_device_reset_internal(kind);
    if (surface) {
        info.surface_supported = pr_backend_is_supported(kind, surface);
    }

    *out_info = info;
    return PR_OK;
}

static const PR_BackendOps *pr_select_backend(PR_BackendKind kind)
{
    switch (kind) {
        case PR_BACKEND_NULL:      return pr_backend_ops_null();
        case PR_BACKEND_MEMORY:    return pr_backend_ops_memory();
        case PR_BACKEND_WIN32_GDI: return pr_backend_ops_win32_gdi();
        case PR_BACKEND_WIN32_GL:  return pr_backend_ops_win32_gl();
        case PR_BACKEND_WIN32_DX9:   return pr_backend_ops_win32_dx9();
        case PR_BACKEND_WIN32_D3D11: return pr_backend_ops_win32_d3d11();
        case PR_BACKEND_VULKAN:     return pr_backend_ops_vulkan();
        default:                   break;
    }

    return (const PR_BackendOps *)0;
}

static int pr_allocate_stage(int width,
                             int height,
                             PR_TargetDesc *out_stage,
                             void **out_pixels)
{
    size_t pixel_count;
    size_t total_bytes;
    void *pixels;

    if (!out_stage || !out_pixels || width <= 0 || height <= 0) {
        return PR_ERR_INVALID_ARG;
    }
    if (width > (INT_MAX / 4)) {
        return PR_ERR_INVALID_ARG;
    }
    if (pr_multiply_size((size_t)width, (size_t)height, &pixel_count) != 0) {
        return PR_ERR_INVALID_ARG;
    }
    if (pr_multiply_size(pixel_count, 4u, &total_bytes) != 0) {
        return PR_ERR_INVALID_ARG;
    }

    pixels = malloc(total_bytes);
    if (!pixels) {
        return PR_ERR_OOM;
    }
    memset(pixels, 0, total_bytes);

    out_stage->pixels = pixels;
    out_stage->width = width;
    out_stage->height = height;
    out_stage->stride_bytes = width * 4;
    out_stage->format = PR_PIXEL_ARGB8888;
    *out_pixels = pixels;
    return PR_OK;
}

int pr_reallocate_stage(PR_Presenter *presenter, int width, int height)
{
    PR_TargetDesc stage;
    void *pixels;
    int rc;

    if (!presenter) {
        return PR_ERR_INVALID_ARG;
    }

    rc = pr_allocate_stage(width, height, &stage, &pixels);
    if (rc != PR_OK) {
        return rc;
    }

    if (presenter->stage_pixels) {
        free(presenter->stage_pixels);
    }

    presenter->stage_pixels = pixels;
    presenter->stage = stage;
    return PR_OK;
}

static void pr_get_display_dims(const PR_FrameDesc *source,
                                const PR_OutputPolicy *policy,
                                int *out_w,
                                int *out_h)
{
    int rot;

    rot = (policy->rotation_quadrants & 3);
    if (rot & 1) {
        *out_w = source->height;
        *out_h = source->width;
    } else {
        *out_w = source->width;
        *out_h = source->height;
    }
}

static void pr_compute_viewport(const PR_FrameDesc *source,
                                const PR_TargetDesc *target,
                                const PR_OutputPolicy *policy,
                                PR_Viewport *out_vp)
{
    int sw;
    int sh;
    int dw;
    int dh;
    int w;
    int h;
    int scale;
    pr_fixed fx;
    pr_fixed fy;
    pr_fixed fscale;

    pr_get_display_dims(source, policy, &sw, &sh);

    dw = target->width;
    dh = target->height;
    w = dw;
    h = dh;

    if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0) {
        out_vp->x = 0;
        out_vp->y = 0;
        out_vp->w = 0;
        out_vp->h = 0;
        out_vp->src_display_w = 1;
        out_vp->src_display_h = 1;
        return;
    }

    switch (policy->scale_mode) {
        case PR_SCALE_STRETCH:
            w = dw;
            h = dh;
            break;

        case PR_SCALE_CENTER:
            w = sw;
            h = sh;
            break;

        case PR_SCALE_INTEGER:
            scale = 0;
            if (sw > 0 && sh > 0) {
                scale = dw / sw;
                if ((dh / sh) < scale) {
                    scale = dh / sh;
                }
            }
            if (scale >= 1) {
                w = sw * scale;
                h = sh * scale;
                break;
            }
            /* fall through */

        case PR_SCALE_FIT:
            fx = pr_fixed_from_ratio(dw, sw);
            fy = pr_fixed_from_ratio(dh, sh);
            fscale = (fx < fy) ? fx : fy;
            w = pr_fixed_to_int_floor(pr_fixed_mul(pr_fixed_from_int(sw), fscale));
            h = pr_fixed_to_int_floor(pr_fixed_mul(pr_fixed_from_int(sh), fscale));
            if (w < 1) {
                w = 1;
            }
            if (h < 1) {
                h = 1;
            }
            break;

        case PR_SCALE_FILL:
            fx = pr_fixed_from_ratio(dw, sw);
            fy = pr_fixed_from_ratio(dh, sh);
            fscale = (fx > fy) ? fx : fy;
            w = pr_fixed_to_int_floor(pr_fixed_mul(pr_fixed_from_int(sw), fscale));
            h = pr_fixed_to_int_floor(pr_fixed_mul(pr_fixed_from_int(sh), fscale));
            if (w < 1) {
                w = 1;
            }
            if (h < 1) {
                h = 1;
            }
            break;

        default:
            break;
    }

    out_vp->x = (dw - w) / 2;
    out_vp->y = (dh - h) / 2;
    out_vp->w = w;
    out_vp->h = h;
    out_vp->src_display_w = sw;
    out_vp->src_display_h = sh;
}

static pr_fixed pr_fixed_from_index_ratio(int index, int src_size, int dst_size)
{
    if (src_size <= 1 || dst_size <= 1) {
        return 0;
    }
    return pr_fixed_mul_int(pr_fixed_from_ratio(src_size - 1, dst_size - 1), index);
}

static void pr_map_display_to_source_fixed(const PR_FrameDesc *source,
                                           const PR_OutputPolicy *policy,
                                           int display_w,
                                           int display_h,
                                           pr_fixed display_x,
                                           pr_fixed display_y,
                                           pr_fixed *out_src_x,
                                           pr_fixed *out_src_y)
{
    pr_fixed dx;
    pr_fixed dy;
    pr_fixed max_display_x;
    pr_fixed max_display_y;
    pr_fixed max_source_x;
    pr_fixed max_source_y;
    int rot;

    dx = display_x;
    dy = display_y;

    max_display_x = pr_fixed_from_int(display_w - 1);
    max_display_y = pr_fixed_from_int(display_h - 1);
    max_source_x = pr_fixed_from_int(source->width - 1);
    max_source_y = pr_fixed_from_int(source->height - 1);

    if (policy->flip_x) {
        dx = max_display_x - dx;
    }
    if (policy->flip_y) {
        dy = max_display_y - dy;
    }

    rot = policy->rotation_quadrants & 3;
    switch (rot) {
        case 0:
            *out_src_x = dx;
            *out_src_y = dy;
            break;

        case 1:
            *out_src_x = dy;
            *out_src_y = max_source_y - dx;
            break;

        case 2:
            *out_src_x = max_source_x - dx;
            *out_src_y = max_source_y - dy;
            break;

        case 3:
            *out_src_x = max_source_x - dy;
            *out_src_y = dx;
            break;

        default:
            *out_src_x = dx;
            *out_src_y = dy;
            break;
    }
}

static pr_u32 pr_sample_nearest(const PR_FrameDesc *source, pr_fixed sx, pr_fixed sy)
{
    int ix;
    int iy;

    ix = pr_fixed_to_int_round(sx);
    iy = pr_fixed_to_int_round(sy);

    if (ix < 0) {
        ix = 0;
    }
    if (iy < 0) {
        iy = 0;
    }
    if (ix >= source->width) {
        ix = source->width - 1;
    }
    if (iy >= source->height) {
        iy = source->height - 1;
    }

    return pr_read_frame_pixel_unchecked(source, ix, iy);
}

static pr_u32 pr_lerp_u32_256(pr_u32 a, pr_u32 b, pr_u32 t)
{
    return (a * (256u - t) + b * t + 128u) >> 8;
}

static void pr_color_to_premult(pr_u32 color,
                                pr_u32 *out_a,
                                pr_u32 *out_rp,
                                pr_u32 *out_gp,
                                pr_u32 *out_bp)
{
    pr_u32 a;

    a = (pr_u32)pr_color_a(color);
    *out_a = a;
    *out_rp = (pr_u32)pr_color_r(color) * a;
    *out_gp = (pr_u32)pr_color_g(color) * a;
    *out_bp = (pr_u32)pr_color_b(color) * a;
}

static pr_u32 pr_sample_bilinear(const PR_FrameDesc *source, pr_fixed sx, pr_fixed sy)
{
    int x0;
    int y0;
    int x1;
    int y1;
    pr_u32 c00;
    pr_u32 c10;
    pr_u32 c01;
    pr_u32 c11;
    pr_u32 fx;
    pr_u32 fy;
    pr_u32 a00;
    pr_u32 a10;
    pr_u32 a01;
    pr_u32 a11;
    pr_u32 rp00;
    pr_u32 rp10;
    pr_u32 rp01;
    pr_u32 rp11;
    pr_u32 gp00;
    pr_u32 gp10;
    pr_u32 gp01;
    pr_u32 gp11;
    pr_u32 bp00;
    pr_u32 bp10;
    pr_u32 bp01;
    pr_u32 bp11;
    pr_u32 top_a;
    pr_u32 bot_a;
    pr_u32 top_rp;
    pr_u32 bot_rp;
    pr_u32 top_gp;
    pr_u32 bot_gp;
    pr_u32 top_bp;
    pr_u32 bot_bp;
    pr_u32 out_a;
    pr_u32 out_rp;
    pr_u32 out_gp;
    pr_u32 out_bp;

    x0 = pr_fixed_to_int_floor(sx);
    y0 = pr_fixed_to_int_floor(sy);

    if (x0 < 0) {
        x0 = 0;
        sx = 0;
    }
    if (y0 < 0) {
        y0 = 0;
        sy = 0;
    }

    if (x0 >= source->width - 1) {
        x0 = source->width - 1;
        x1 = x0;
        fx = 0u;
    } else {
        x1 = x0 + 1;
        fx = (((pr_u32)sx & (pr_u32)PR_FIXED_FRAC_MASK) + 128u) >> 8;
        if (fx > 256u) {
            fx = 256u;
        }
    }

    if (y0 >= source->height - 1) {
        y0 = source->height - 1;
        y1 = y0;
        fy = 0u;
    } else {
        y1 = y0 + 1;
        fy = (((pr_u32)sy & (pr_u32)PR_FIXED_FRAC_MASK) + 128u) >> 8;
        if (fy > 256u) {
            fy = 256u;
        }
    }

    c00 = pr_read_frame_pixel_unchecked(source, x0, y0);
    c10 = pr_read_frame_pixel_unchecked(source, x1, y0);
    c01 = pr_read_frame_pixel_unchecked(source, x0, y1);
    c11 = pr_read_frame_pixel_unchecked(source, x1, y1);

    pr_color_to_premult(c00, &a00, &rp00, &gp00, &bp00);
    pr_color_to_premult(c10, &a10, &rp10, &gp10, &bp10);
    pr_color_to_premult(c01, &a01, &rp01, &gp01, &bp01);
    pr_color_to_premult(c11, &a11, &rp11, &gp11, &bp11);

    top_a = pr_lerp_u32_256(a00, a10, fx);
    bot_a = pr_lerp_u32_256(a01, a11, fx);
    out_a = pr_lerp_u32_256(top_a, bot_a, fy);

    top_rp = pr_lerp_u32_256(rp00, rp10, fx);
    bot_rp = pr_lerp_u32_256(rp01, rp11, fx);
    out_rp = pr_lerp_u32_256(top_rp, bot_rp, fy);

    top_gp = pr_lerp_u32_256(gp00, gp10, fx);
    bot_gp = pr_lerp_u32_256(gp01, gp11, fx);
    out_gp = pr_lerp_u32_256(top_gp, bot_gp, fy);

    top_bp = pr_lerp_u32_256(bp00, bp10, fx);
    bot_bp = pr_lerp_u32_256(bp01, bp11, fx);
    out_bp = pr_lerp_u32_256(top_bp, bot_bp, fy);

    if (out_a == 0u) {
        return 0u;
    }

    return pr_pack_argb((pr_u8)out_a,
                        pr_unpremultiply_channel(out_rp, out_a),
                        pr_unpremultiply_channel(out_gp, out_a),
                        pr_unpremultiply_channel(out_bp, out_a));
}

static void pr_fast_copy_frame_rows(PR_TargetDesc *target,
                                    const PR_FrameDesc *source,
                                    int src_x,
                                    int src_y,
                                    int width,
                                    int height,
                                    int dst_x,
                                    int dst_y)
{
    int y;

    switch (source->format) {
        case PR_PIXEL_XRGB8888:
        case PR_PIXEL_ARGB8888:
            for (y = 0; y < height; ++y) {
                const pr_u8 *src_row;
                pr_u8 *dst_row;
                int x;

                src_row = ((const pr_u8 *)source->pixels) +
                          (size_t)(src_y + y) * (size_t)source->stride_bytes +
                          (size_t)src_x * 4u;
                dst_row = ((pr_u8 *)target->pixels) +
                          (size_t)(dst_y + y) * (size_t)target->stride_bytes +
                          (size_t)dst_x * 4u;
                for (x = 0; x < width; ++x) {
                    pr_u32 color;

                    color = pr_read_argb32_word(src_row, x) | 0xFF000000u;
                    pr_write_argb32_word(dst_row, x, color);
                }
            }
            break;

        case PR_PIXEL_RGB565:
            for (y = 0; y < height; ++y) {
                const pr_u8 *src_row;
                pr_u8 *dst_row;
                int x;

                src_row = ((const pr_u8 *)source->pixels) +
                          (size_t)(src_y + y) * (size_t)source->stride_bytes +
                          (size_t)src_x * 2u;
                dst_row = ((pr_u8 *)target->pixels) +
                          (size_t)(dst_y + y) * (size_t)target->stride_bytes +
                          (size_t)dst_x * 4u;
                for (x = 0; x < width; ++x) {
                    pr_write_argb32_word(dst_row, x, pr_rgb565_to_argb(pr_read_u16_word(src_row, x)));
                }
            }
            break;

        case PR_PIXEL_A8:
            for (y = 0; y < height; ++y) {
                pr_u8 *dst_row;
                int x;

                dst_row = ((pr_u8 *)target->pixels) +
                          (size_t)(dst_y + y) * (size_t)target->stride_bytes +
                          (size_t)dst_x * 4u;
                for (x = 0; x < width; ++x) {
                    pr_write_argb32_word(dst_row, x, 0xFFFFFFFFu);
                }
            }
            break;

        default:
            break;
    }
}

static int pr_fast_copy_frame_supported(const PR_TargetDesc *target,
                                        const PR_FrameDesc *source,
                                        const PR_OutputPolicy *policy,
                                        int dst_x,
                                        int dst_y,
                                        int dst_w,
                                        int dst_h,
                                        pr_u32 modulate)
{
    if (!target || !source || !policy) {
        return 0;
    }
    if (target->format != PR_PIXEL_ARGB8888) {
        return 0;
    }
    if ((policy->rotation_quadrants & 3) != 0 || policy->flip_x || policy->flip_y) {
        return 0;
    }
    if (policy->filter_mode != PR_FILTER_NEAREST) {
        return 0;
    }
    if (modulate != 0xFFFFFFFFu) {
        return 0;
    }
    if (dst_w != source->width || dst_h != source->height) {
        return 0;
    }
    if (dst_x < 0 || dst_y < 0 || (dst_x + dst_w) > target->width || (dst_y + dst_h) > target->height) {
        return 0;
    }
    if (source->format == PR_PIXEL_ARGB8888 && policy->allow_source_alpha) {
        return 0;
    }
    if (source->format != PR_PIXEL_XRGB8888 &&
        source->format != PR_PIXEL_ARGB8888 &&
        source->format != PR_PIXEL_RGB565 &&
        source->format != PR_PIXEL_A8) {
        return 0;
    }
    if (source->format == PR_PIXEL_A8 && policy->allow_source_alpha) {
        return 0;
    }

    return 1;
}

static int pr_try_fast_copy_frame(PR_TargetDesc *target,
                                  const PR_FrameDesc *source,
                                  const PR_OutputPolicy *policy,
                                  int dst_x,
                                  int dst_y,
                                  int dst_w,
                                  int dst_h,
                                  pr_u32 modulate)
{
    if (!pr_fast_copy_frame_supported(target,
                                      source,
                                      policy,
                                      dst_x,
                                      dst_y,
                                      dst_w,
                                      dst_h,
                                      modulate)) {
        return 0;
    }

    pr_fast_copy_frame_rows(target,
                            source,
                            0,
                            0,
                            source->width,
                            source->height,
                            dst_x,
                            dst_y);
    return 1;
}

static int pr_try_fast_copy_frame_region(PR_TargetDesc *target,
                                         const PR_FrameDesc *source,
                                         const PR_OutputPolicy *policy,
                                         int dst_x,
                                         int dst_y,
                                         int dst_w,
                                         int dst_h,
                                         pr_u32 modulate,
                                         const PR_RectI *clip_rect)
{
    int copy_x0;
    int copy_y0;
    int copy_x1;
    int copy_y1;

    if (!clip_rect) {
        return pr_try_fast_copy_frame(target,
                                      source,
                                      policy,
                                      dst_x,
                                      dst_y,
                                      dst_w,
                                      dst_h,
                                      modulate);
    }
    if (!pr_fast_copy_frame_supported(target,
                                      source,
                                      policy,
                                      dst_x,
                                      dst_y,
                                      dst_w,
                                      dst_h,
                                      modulate)) {
        return 0;
    }

    copy_x0 = dst_x;
    copy_y0 = dst_y;
    copy_x1 = dst_x + dst_w;
    copy_y1 = dst_y + dst_h;

    if (copy_x0 < clip_rect->x) {
        copy_x0 = clip_rect->x;
    }
    if (copy_y0 < clip_rect->y) {
        copy_y0 = clip_rect->y;
    }
    if (copy_x1 > clip_rect->x + clip_rect->w) {
        copy_x1 = clip_rect->x + clip_rect->w;
    }
    if (copy_y1 > clip_rect->y + clip_rect->h) {
        copy_y1 = clip_rect->y + clip_rect->h;
    }

    if (copy_x0 >= copy_x1 || copy_y0 >= copy_y1) {
        return 1;
    }

    pr_fast_copy_frame_rows(target,
                            source,
                            copy_x0 - dst_x,
                            copy_y0 - dst_y,
                            copy_x1 - copy_x0,
                            copy_y1 - copy_y0,
                            copy_x0,
                            copy_y0);
    return 1;
}

static void pr_draw_frame_region(PR_TargetDesc *target,
                                 const PR_FrameDesc *source,
                                 const PR_OutputPolicy *policy,
                                 int dst_x,
                                 int dst_y,
                                 int dst_w,
                                 int dst_h,
                                 pr_u32 modulate,
                                 const PR_RectI *clip_rect)
{
    int display_w;
    int display_h;
    int x0;
    int y0;
    int x1;
    int y1;
    int y;
    pr_fixed fy;
    pr_fixed step_x;
    pr_fixed step_y;

    if (!target || !source || !target->pixels || !source->pixels) {
        return;
    }
    if (pr_validate_frame_desc(source) != 0) {
        return;
    }
    if (dst_w <= 0 || dst_h <= 0) {
        return;
    }

    pr_get_display_dims(source, policy, &display_w, &display_h);

    x0 = dst_x;
    y0 = dst_y;
    x1 = dst_x + dst_w;
    y1 = dst_y + dst_h;

    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (x1 > target->width) {
        x1 = target->width;
    }
    if (y1 > target->height) {
        y1 = target->height;
    }
    if (clip_rect) {
        if (x0 < clip_rect->x) {
            x0 = clip_rect->x;
        }
        if (y0 < clip_rect->y) {
            y0 = clip_rect->y;
        }
        if (x1 > clip_rect->x + clip_rect->w) {
            x1 = clip_rect->x + clip_rect->w;
        }
        if (y1 > clip_rect->y + clip_rect->h) {
            y1 = clip_rect->y + clip_rect->h;
        }
    }

    if (x0 >= x1 || y0 >= y1) {
        return;
    }

    if (pr_try_fast_copy_frame_region(target,
                                      source,
                                      policy,
                                      dst_x,
                                      dst_y,
                                      dst_w,
                                      dst_h,
                                      modulate,
                                      clip_rect)) {
        return;
    }

    step_x = pr_fixed_from_index_ratio(1, display_w, dst_w);
    step_y = pr_fixed_from_index_ratio(1, display_h, dst_h);

    fy = pr_fixed_from_index_ratio(y0 - dst_y, display_h, dst_h);
    for (y = y0; y < y1; ++y) {
        int x;
        pr_fixed fx;

        fx = pr_fixed_from_index_ratio(x0 - dst_x, display_w, dst_w);
        for (x = x0; x < x1; ++x) {
            pr_fixed sx;
            pr_fixed sy;
            pr_u32 color;

            pr_map_display_to_source_fixed(source,
                                           policy,
                                           display_w,
                                           display_h,
                                           fx,
                                           fy,
                                           &sx,
                                           &sy);

            if (policy->filter_mode == PR_FILTER_BILINEAR) {
                color = pr_sample_bilinear(source, sx, sy);
            } else {
                color = pr_sample_nearest(source, sx, sy);
            }

            color = pr_modulate_color(color, modulate);
            if (!policy->allow_source_alpha) {
                color = (color & 0x00FFFFFFu) | 0xFF000000u;
            }

            pr_stage_write_blended(target, x, y, color);
            fx = (pr_fixed)(fx + step_x);
        }
        fy = (pr_fixed)(fy + step_y);
    }
}

static int pr_presenter_should_tile_compose(const PR_Presenter *presenter,
                                            int dst_w,
                                            int dst_h)
{
    if (!presenter || presenter->tile_width <= 0 || presenter->tile_height <= 0) {
        return 0;
    }

    return (dst_w > presenter->tile_width || dst_h > presenter->tile_height) ? 1 : 0;
}

static void pr_draw_frame_tiled(PR_Presenter *presenter,
                                PR_TargetDesc *target,
                                const PR_FrameDesc *source,
                                const PR_OutputPolicy *policy,
                                int dst_x,
                                int dst_y,
                                int dst_w,
                                int dst_h,
                                pr_u32 modulate)
{
    int tx0;
    int ty0;
    int tx1;
    int ty1;
    int tx;
    int ty;

    if (!presenter || !target) {
        return;
    }
    if (!pr_presenter_should_tile_compose(presenter, dst_w, dst_h)) {
        pr_draw_frame_region(target, source, policy, dst_x, dst_y, dst_w, dst_h, modulate, (const PR_RectI *)0);
        return;
    }

    tx0 = dst_x / presenter->tile_width;
    ty0 = dst_y / presenter->tile_height;
    tx1 = (dst_x + dst_w - 1) / presenter->tile_width;
    ty1 = (dst_y + dst_h - 1) / presenter->tile_height;
    if (tx0 < 0) {
        tx0 = 0;
    }
    if (ty0 < 0) {
        ty0 = 0;
    }

    for (ty = ty0; ty <= ty1; ++ty) {
        for (tx = tx0; tx <= tx1; ++tx) {
            PR_RectI tile_rect;

            pr_recti_make_tile(presenter, tx, ty, &tile_rect);
            pr_draw_frame_region(target,
                                 source,
                                 policy,
                                 dst_x,
                                 dst_y,
                                 dst_w,
                                 dst_h,
                                 modulate,
                                 &tile_rect);
        }
    }
}

static void pr_presenter_draw_frame(PR_Presenter *presenter,
                                    PR_TargetDesc *target,
                                    const PR_FrameDesc *source,
                                    const PR_OutputPolicy *policy,
                                    int dst_x,
                                    int dst_y,
                                    int dst_w,
                                    int dst_h,
                                    pr_u32 modulate)
{
    if (!presenter || !target) {
        return;
    }

    if (pr_presenter_should_tile_compose(presenter, dst_w, dst_h)) {
        pr_draw_frame_tiled(presenter,
                            target,
                            source,
                            policy,
                            dst_x,
                            dst_y,
                            dst_w,
                            dst_h,
                            modulate);
        return;
    }

    pr_draw_frame_region(target,
                         source,
                         policy,
                         dst_x,
                         dst_y,
                         dst_w,
                         dst_h,
                         modulate,
                         (const PR_RectI *)0);
}

static int pr_fixed_to_int_ceil(pr_fixed value)
{
    if (value >= 0) {
        return (int)((value + (PR_FIXED_ONE - 1)) >> PR_FIXED_SHIFT);
    }
    return (int)(-((-value) >> PR_FIXED_SHIFT));
}

static void pr_fill_rect_stage(PR_TargetDesc *target,
                               int x0,
                               int y0,
                               int x1,
                               int y1,
                               pr_u32 color)
{
    int x;
    int y;

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > target->width) x1 = target->width;
    if (y1 > target->height) y1 = target->height;

    if (x0 >= x1 || y0 >= y1) {
        return;
    }
    if (pr_color_a(color) == 0u) {
        return;
    }

    if (target->format == PR_PIXEL_ARGB8888 && pr_color_a(color) == 255u) {
        pr_u8 *first_row;
        size_t row_bytes;

        first_row = ((pr_u8 *)target->pixels) + ((size_t)y0 * (size_t)target->stride_bytes) + ((size_t)x0 * 4u);
        row_bytes = (size_t)(x1 - x0) * 4u;
        pr_fill_argb32_row(first_row, x1 - x0, color);
        for (y = y0 + 1; y < y1; ++y) {
            pr_u8 *row;

            row = ((pr_u8 *)target->pixels) + ((size_t)y * (size_t)target->stride_bytes) + ((size_t)x0 * 4u);
            memcpy(row, first_row, row_bytes);
        }
        return;
    }

    for (y = y0; y < y1; ++y) {
        for (x = x0; x < x1; ++x) {
            pr_stage_write_blended(target, x, y, color);
        }
    }
}

static void pr_draw_line_stage(PR_TargetDesc *target,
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

    if (y0 == y1) {
        if (x0 > x1) {
            int t;

            t = x0;
            x0 = x1;
            x1 = t;
        }
        pr_fill_rect_stage(target, x0, y0, x1 + 1, y0 + 1, color);
        return;
    }
    if (x0 == x1) {
        if (y0 > y1) {
            int t;

            t = y0;
            y0 = y1;
            y1 = t;
        }
        pr_fill_rect_stage(target, x0, y0, x0 + 1, y1 + 1, color);
        return;
    }

    dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    dy = (y1 > y0) ? (y1 - y0) : (y0 - y1);
    sx = (x0 < x1) ? 1 : -1;
    sy = (y0 < y1) ? 1 : -1;
    err = dx - dy;

    for (;;) {
        pr_stage_write_blended(target, x0, y0, color);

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

static void pr_dirty_add_command(PR_Presenter *presenter, const PR_Command *cmd)
{
    if (!presenter || !cmd) {
        return;
    }

    switch (cmd->kind) {
        case PR_CMD_CLEAR:
            pr_presenter_add_dirty_box(presenter,
                                       0,
                                       0,
                                       presenter->stage.width,
                                       presenter->stage.height);
            break;

        case PR_CMD_FILL_RECT:
            pr_presenter_add_dirty_box(presenter,
                                       pr_fixed_to_int_floor(cmd->u.fill_rect.x),
                                       pr_fixed_to_int_floor(cmd->u.fill_rect.y),
                                       pr_fixed_to_int_ceil(cmd->u.fill_rect.w),
                                       pr_fixed_to_int_ceil(cmd->u.fill_rect.h));
            break;

        case PR_CMD_FRAME_RECT:
            pr_presenter_add_dirty_box(presenter,
                                       pr_fixed_to_int_floor(cmd->u.frame_rect.x),
                                       pr_fixed_to_int_floor(cmd->u.frame_rect.y),
                                       pr_fixed_to_int_ceil(cmd->u.frame_rect.w),
                                       pr_fixed_to_int_ceil(cmd->u.frame_rect.h));
            break;

        case PR_CMD_LINE:
        {
            int x0;
            int y0;
            int x1;
            int y1;
            int min_x;
            int min_y;
            int max_x;
            int max_y;

            x0 = pr_fixed_to_int_round(cmd->u.line.x0);
            y0 = pr_fixed_to_int_round(cmd->u.line.y0);
            x1 = pr_fixed_to_int_round(cmd->u.line.x1);
            y1 = pr_fixed_to_int_round(cmd->u.line.y1);
            min_x = (x0 < x1) ? x0 : x1;
            min_y = (y0 < y1) ? y0 : y1;
            max_x = (x0 > x1) ? x0 : x1;
            max_y = (y0 > y1) ? y0 : y1;

            pr_presenter_add_dirty_box(presenter,
                                       min_x,
                                       min_y,
                                       (max_x - min_x) + 1,
                                       (max_y - min_y) + 1);
            break;
        }

        case PR_CMD_BLIT:
            pr_presenter_add_dirty_box(presenter,
                                       pr_fixed_to_int_floor(cmd->u.blit.x),
                                       pr_fixed_to_int_floor(cmd->u.blit.y),
                                       pr_fixed_to_int_ceil(cmd->u.blit.w),
                                       pr_fixed_to_int_ceil(cmd->u.blit.h));
            break;

        default:
            break;
    }
}

typedef struct PR_CommandIndexBin {
    int *indices;
    int count;
    int capacity;
} PR_CommandIndexBin;

static void pr_fill_rect_stage_clipped(PR_TargetDesc *target,
                                       int x0,
                                       int y0,
                                       int x1,
                                       int y1,
                                       pr_u32 color,
                                       const PR_RectI *clip_rect)
{
    if (clip_rect) {
        if (x0 < clip_rect->x) {
            x0 = clip_rect->x;
        }
        if (y0 < clip_rect->y) {
            y0 = clip_rect->y;
        }
        if (x1 > clip_rect->x + clip_rect->w) {
            x1 = clip_rect->x + clip_rect->w;
        }
        if (y1 > clip_rect->y + clip_rect->h) {
            y1 = clip_rect->y + clip_rect->h;
        }
    }

    pr_fill_rect_stage(target, x0, y0, x1, y1, color);
}

static void pr_stage_write_blended_clipped(PR_TargetDesc *target,
                                           int x,
                                           int y,
                                           pr_u32 color,
                                           const PR_RectI *clip_rect)
{
    if (clip_rect) {
        if (x < clip_rect->x || y < clip_rect->y ||
            x >= clip_rect->x + clip_rect->w ||
            y >= clip_rect->y + clip_rect->h) {
            return;
        }
    }

    pr_stage_write_blended(target, x, y, color);
}

static void pr_draw_line_stage_clipped(PR_TargetDesc *target,
                                       int x0,
                                       int y0,
                                       int x1,
                                       int y1,
                                       pr_u32 color,
                                       const PR_RectI *clip_rect)
{
    int dx;
    int dy;
    int sx;
    int sy;
    int err;
    int e2;

    if (y0 == y1) {
        if (x0 > x1) {
            int t;

            t = x0;
            x0 = x1;
            x1 = t;
        }
        pr_fill_rect_stage_clipped(target, x0, y0, x1 + 1, y0 + 1, color, clip_rect);
        return;
    }
    if (x0 == x1) {
        if (y0 > y1) {
            int t;

            t = y0;
            y0 = y1;
            y1 = t;
        }
        pr_fill_rect_stage_clipped(target, x0, y0, x0 + 1, y1 + 1, color, clip_rect);
        return;
    }

    dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    dy = (y1 > y0) ? (y1 - y0) : (y0 - y1);
    sx = (x0 < x1) ? 1 : -1;
    sy = (y0 < y1) ? 1 : -1;
    err = dx - dy;

    for (;;) {
        pr_stage_write_blended_clipped(target, x0, y0, color, clip_rect);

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

static int pr_command_bounds_for_presenter(const PR_Presenter *presenter,
                                           const PR_Command *cmd,
                                           PR_RectI *out_rect)
{
    PR_RectI rect;
    int x0;
    int y0;
    int x1;
    int y1;
    int min_x;
    int min_y;
    int max_x;
    int max_y;

    if (!presenter || !cmd || !out_rect) {
        return 0;
    }

    switch (cmd->kind) {
        case PR_CMD_CLEAR:
            rect.x = 0;
            rect.y = 0;
            rect.w = presenter->stage.width;
            rect.h = presenter->stage.height;
            break;

        case PR_CMD_FILL_RECT:
            rect.x = pr_fixed_to_int_floor(cmd->u.fill_rect.x);
            rect.y = pr_fixed_to_int_floor(cmd->u.fill_rect.y);
            rect.w = pr_fixed_to_int_ceil(cmd->u.fill_rect.w);
            rect.h = pr_fixed_to_int_ceil(cmd->u.fill_rect.h);
            break;

        case PR_CMD_FRAME_RECT:
            rect.x = pr_fixed_to_int_floor(cmd->u.frame_rect.x);
            rect.y = pr_fixed_to_int_floor(cmd->u.frame_rect.y);
            rect.w = pr_fixed_to_int_ceil(cmd->u.frame_rect.w);
            rect.h = pr_fixed_to_int_ceil(cmd->u.frame_rect.h);
            break;

        case PR_CMD_LINE:
            x0 = pr_fixed_to_int_round(cmd->u.line.x0);
            y0 = pr_fixed_to_int_round(cmd->u.line.y0);
            x1 = pr_fixed_to_int_round(cmd->u.line.x1);
            y1 = pr_fixed_to_int_round(cmd->u.line.y1);
            min_x = (x0 < x1) ? x0 : x1;
            min_y = (y0 < y1) ? y0 : y1;
            max_x = (x0 > x1) ? x0 : x1;
            max_y = (y0 > y1) ? y0 : y1;
            rect.x = min_x;
            rect.y = min_y;
            rect.w = (max_x - min_x) + 1;
            rect.h = (max_y - min_y) + 1;
            break;

        case PR_CMD_BLIT:
            rect.x = pr_fixed_to_int_floor(cmd->u.blit.x);
            rect.y = pr_fixed_to_int_floor(cmd->u.blit.y);
            rect.w = pr_fixed_to_int_ceil(cmd->u.blit.w);
            rect.h = pr_fixed_to_int_ceil(cmd->u.blit.h);
            break;

        default:
            return 0;
    }

    if (rect.w <= 0 || rect.h <= 0) {
        return 0;
    }
    if (!pr_recti_clip_to_target(&rect, &presenter->stage)) {
        return 0;
    }

    *out_rect = rect;
    return 1;
}

static int pr_command_bin_append(PR_CommandIndexBin *bin, int index)
{
    int new_capacity;
    int *new_indices;

    if (!bin) {
        return PR_ERR_INVALID_ARG;
    }

    if (bin->count >= bin->capacity) {
        new_capacity = (bin->capacity > 0) ? (bin->capacity * 2) : 8;
        if (new_capacity <= bin->count) {
            new_capacity = bin->count + 1;
        }
        new_indices = (int *)realloc(bin->indices, (size_t)new_capacity * sizeof(int));
        if (!new_indices) {
            return PR_ERR_OOM;
        }
        bin->indices = new_indices;
        bin->capacity = new_capacity;
    }

    bin->indices[bin->count] = index;
    bin->count += 1;
    return PR_OK;
}

static void pr_command_bins_destroy(PR_CommandIndexBin *bins, int tile_count)
{
    int i;

    if (!bins) {
        return;
    }

    for (i = 0; i < tile_count; ++i) {
        if (bins[i].indices) {
            free(bins[i].indices);
        }
    }

    free(bins);
}

static int pr_presenter_should_bin_commands_by_tile(const PR_Presenter *presenter,
                                                    const PR_CommandList *commands)
{
    int tiles_x;
    int tiles_y;
    int tile_count;

    if (!presenter || !commands || commands->count < 8) {
        return 0;
    }
    if (presenter->tile_width <= 0 || presenter->tile_height <= 0) {
        return 0;
    }

    tiles_x = (presenter->stage.width + presenter->tile_width - 1) / presenter->tile_width;
    tiles_y = (presenter->stage.height + presenter->tile_height - 1) / presenter->tile_height;
    tile_count = tiles_x * tiles_y;
    if (tile_count <= 1 || tile_count > 1024) {
        return 0;
    }

    return 1;
}

static int pr_build_command_tile_bins(const PR_Presenter *presenter,
                                      const PR_CommandList *commands,
                                      PR_CommandIndexBin **out_bins,
                                      int *out_tiles_x,
                                      int *out_tiles_y)
{
    PR_CommandIndexBin *bins;
    int tiles_x;
    int tiles_y;
    int tile_count;
    int i;

    if (!presenter || !commands || !out_bins || !out_tiles_x || !out_tiles_y) {
        return PR_ERR_INVALID_ARG;
    }

    tiles_x = (presenter->stage.width + presenter->tile_width - 1) / presenter->tile_width;
    tiles_y = (presenter->stage.height + presenter->tile_height - 1) / presenter->tile_height;
    tile_count = tiles_x * tiles_y;
    if (tile_count <= 1) {
        return PR_ERR_UNSUPPORTED;
    }

    bins = (PR_CommandIndexBin *)calloc((size_t)tile_count, sizeof(PR_CommandIndexBin));
    if (!bins) {
        return PR_ERR_OOM;
    }

    for (i = 0; i < commands->count; ++i) {
        PR_RectI rect;
        int tx0;
        int ty0;
        int tx1;
        int ty1;
        int tx;
        int ty;

        if (!pr_command_bounds_for_presenter(presenter, &commands->items[i], &rect)) {
            continue;
        }

        tx0 = rect.x / presenter->tile_width;
        ty0 = rect.y / presenter->tile_height;
        tx1 = (rect.x + rect.w - 1) / presenter->tile_width;
        ty1 = (rect.y + rect.h - 1) / presenter->tile_height;

        for (ty = ty0; ty <= ty1; ++ty) {
            for (tx = tx0; tx <= tx1; ++tx) {
                int rc;
                int tile_index;

                tile_index = ty * tiles_x + tx;
                rc = pr_command_bin_append(&bins[tile_index], i);
                if (rc != PR_OK) {
                    pr_command_bins_destroy(bins, tile_count);
                    return rc;
                }
            }
        }
    }

    *out_bins = bins;
    *out_tiles_x = tiles_x;
    *out_tiles_y = tiles_y;
    return PR_OK;
}

static void pr_execute_clear_batch(PR_Presenter *presenter,
                                   PR_TargetDesc *target,
                                   const PR_Command *commands,
                                   int count)
{
    if (!presenter || !target || !commands || count <= 0) {
        return;
    }

    pr_presenter_add_dirty_box(presenter,
                               0,
                               0,
                               presenter->stage.width,
                               presenter->stage.height);
    pr_stage_fill(target, commands[0].u.clear.color);
}

static void pr_execute_clear_batch_clipped(PR_TargetDesc *target,
                                           const PR_Command *commands,
                                           int count,
                                           const PR_RectI *clip_rect)
{
    if (!target || !commands || count <= 0) {
        return;
    }

    if (clip_rect) {
        pr_fill_rect_stage(target,
                           clip_rect->x,
                           clip_rect->y,
                           clip_rect->x + clip_rect->w,
                           clip_rect->y + clip_rect->h,
                           commands[0].u.clear.color);
    } else {
        pr_stage_fill(target, commands[0].u.clear.color);
    }
}

static void pr_execute_fill_rect_batch(PR_Presenter *presenter,
                                       PR_TargetDesc *target,
                                       const PR_Command *commands,
                                       int count)
{
    int i;

    if (!presenter || !target || !commands || count <= 0) {
        return;
    }

    for (i = 0; i < count; ++i) {
        int x0;
        int y0;
        int x1;
        int y1;
        const PR_Command *cmd;

        cmd = &commands[i];
        pr_dirty_add_command(presenter, cmd);
        x0 = pr_fixed_to_int_floor(cmd->u.fill_rect.x);
        y0 = pr_fixed_to_int_floor(cmd->u.fill_rect.y);
        x1 = pr_fixed_to_int_ceil((pr_fixed)(cmd->u.fill_rect.x + cmd->u.fill_rect.w));
        y1 = pr_fixed_to_int_ceil((pr_fixed)(cmd->u.fill_rect.y + cmd->u.fill_rect.h));
        pr_fill_rect_stage(target, x0, y0, x1, y1, cmd->u.fill_rect.color);
    }
}

static void pr_execute_fill_rect_batch_clipped(PR_TargetDesc *target,
                                               const PR_Command *commands,
                                               int count,
                                               const PR_RectI *clip_rect)
{
    int i;

    if (!target || !commands || count <= 0) {
        return;
    }

    for (i = 0; i < count; ++i) {
        int x0;
        int y0;
        int x1;
        int y1;
        const PR_Command *cmd;

        cmd = &commands[i];
        x0 = pr_fixed_to_int_floor(cmd->u.fill_rect.x);
        y0 = pr_fixed_to_int_floor(cmd->u.fill_rect.y);
        x1 = pr_fixed_to_int_ceil((pr_fixed)(cmd->u.fill_rect.x + cmd->u.fill_rect.w));
        y1 = pr_fixed_to_int_ceil((pr_fixed)(cmd->u.fill_rect.y + cmd->u.fill_rect.h));
        pr_fill_rect_stage_clipped(target, x0, y0, x1, y1, cmd->u.fill_rect.color, clip_rect);
    }
}

static void pr_execute_frame_rect_batch(PR_Presenter *presenter,
                                        PR_TargetDesc *target,
                                        const PR_Command *commands,
                                        int count)
{
    int i;

    if (!presenter || !target || !commands || count <= 0) {
        return;
    }

    for (i = 0; i < count; ++i) {
        int x0;
        int y0;
        int x1;
        int y1;
        int t;
        const PR_Command *cmd;

        cmd = &commands[i];
        pr_dirty_add_command(presenter, cmd);
        x0 = pr_fixed_to_int_floor(cmd->u.frame_rect.x);
        y0 = pr_fixed_to_int_floor(cmd->u.frame_rect.y);
        x1 = pr_fixed_to_int_ceil((pr_fixed)(cmd->u.frame_rect.x + cmd->u.frame_rect.w));
        y1 = pr_fixed_to_int_ceil((pr_fixed)(cmd->u.frame_rect.y + cmd->u.frame_rect.h));
        t  = pr_fixed_to_int_ceil(cmd->u.frame_rect.thickness);
        if (t < 1) {
            t = 1;
        }

        pr_fill_rect_stage(target, x0, y0, x1, y0 + t, cmd->u.frame_rect.color);
        pr_fill_rect_stage(target, x0, y1 - t, x1, y1, cmd->u.frame_rect.color);
        pr_fill_rect_stage(target, x0, y0 + t, x0 + t, y1 - t, cmd->u.frame_rect.color);
        pr_fill_rect_stage(target, x1 - t, y0 + t, x1, y1 - t, cmd->u.frame_rect.color);
    }
}

static void pr_execute_frame_rect_batch_clipped(PR_TargetDesc *target,
                                                const PR_Command *commands,
                                                int count,
                                                const PR_RectI *clip_rect)
{
    int i;

    if (!target || !commands || count <= 0) {
        return;
    }

    for (i = 0; i < count; ++i) {
        int x0;
        int y0;
        int x1;
        int y1;
        int t;
        const PR_Command *cmd;

        cmd = &commands[i];
        x0 = pr_fixed_to_int_floor(cmd->u.frame_rect.x);
        y0 = pr_fixed_to_int_floor(cmd->u.frame_rect.y);
        x1 = pr_fixed_to_int_ceil((pr_fixed)(cmd->u.frame_rect.x + cmd->u.frame_rect.w));
        y1 = pr_fixed_to_int_ceil((pr_fixed)(cmd->u.frame_rect.y + cmd->u.frame_rect.h));
        t  = pr_fixed_to_int_ceil(cmd->u.frame_rect.thickness);
        if (t < 1) {
            t = 1;
        }

        pr_fill_rect_stage_clipped(target, x0, y0, x1, y0 + t, cmd->u.frame_rect.color, clip_rect);
        pr_fill_rect_stage_clipped(target, x0, y1 - t, x1, y1, cmd->u.frame_rect.color, clip_rect);
        pr_fill_rect_stage_clipped(target, x0, y0 + t, x0 + t, y1 - t, cmd->u.frame_rect.color, clip_rect);
        pr_fill_rect_stage_clipped(target, x1 - t, y0 + t, x1, y1 - t, cmd->u.frame_rect.color, clip_rect);
    }
}

static void pr_execute_line_batch(PR_Presenter *presenter,
                                  PR_TargetDesc *target,
                                  const PR_Command *commands,
                                  int count)
{
    int i;

    if (!presenter || !target || !commands || count <= 0) {
        return;
    }

    for (i = 0; i < count; ++i) {
        int x0;
        int y0;
        int x1;
        int y1;
        const PR_Command *cmd;

        cmd = &commands[i];
        pr_dirty_add_command(presenter, cmd);
        x0 = pr_fixed_to_int_round(cmd->u.line.x0);
        y0 = pr_fixed_to_int_round(cmd->u.line.y0);
        x1 = pr_fixed_to_int_round(cmd->u.line.x1);
        y1 = pr_fixed_to_int_round(cmd->u.line.y1);
        pr_draw_line_stage(target, x0, y0, x1, y1, cmd->u.line.color);
    }
}

static void pr_execute_line_batch_clipped(PR_TargetDesc *target,
                                          const PR_Command *commands,
                                          int count,
                                          const PR_RectI *clip_rect)
{
    int i;

    if (!target || !commands || count <= 0) {
        return;
    }

    for (i = 0; i < count; ++i) {
        int x0;
        int y0;
        int x1;
        int y1;
        const PR_Command *cmd;

        cmd = &commands[i];
        x0 = pr_fixed_to_int_round(cmd->u.line.x0);
        y0 = pr_fixed_to_int_round(cmd->u.line.y0);
        x1 = pr_fixed_to_int_round(cmd->u.line.x1);
        y1 = pr_fixed_to_int_round(cmd->u.line.y1);
        pr_draw_line_stage_clipped(target, x0, y0, x1, y1, cmd->u.line.color, clip_rect);
    }
}

static void pr_execute_blit_batch(PR_Presenter *presenter,
                                  PR_TargetDesc *target,
                                  const PR_Command *commands,
                                  int count)
{
    PR_OutputPolicy local_policy;
    int i;

    if (!presenter || !target || !commands || count <= 0) {
        return;
    }

    pr_output_policy_default(&local_policy);
    local_policy.filter_mode = commands[0].u.blit.filter_mode;
    pr_sanitize_output_policy(&local_policy);
    local_policy.allow_source_alpha = 1;

    for (i = 0; i < count; ++i) {
        int x;
        int y;
        int w;
        int h;
        const PR_Command *cmd;

        cmd = &commands[i];
        if (pr_validate_frame_desc(&cmd->u.blit.source) != 0) {
            continue;
        }

        pr_dirty_add_command(presenter, cmd);
        local_policy.filter_mode = cmd->u.blit.filter_mode;
        x = pr_fixed_to_int_floor(cmd->u.blit.x);
        y = pr_fixed_to_int_floor(cmd->u.blit.y);
        w = pr_fixed_to_int_ceil(cmd->u.blit.w);
        h = pr_fixed_to_int_ceil(cmd->u.blit.h);

        pr_presenter_draw_frame(presenter,
                                target,
                                &cmd->u.blit.source,
                                &local_policy,
                                x,
                                y,
                                w,
                                h,
                                cmd->u.blit.modulate);
    }
}

static void pr_execute_blit_batch_clipped(PR_Presenter *presenter,
                                          PR_TargetDesc *target,
                                          const PR_Command *commands,
                                          int count,
                                          const PR_RectI *clip_rect)
{
    PR_OutputPolicy local_policy;
    int i;

    if (!presenter || !target || !commands || count <= 0) {
        return;
    }

    pr_output_policy_default(&local_policy);
    local_policy.allow_source_alpha = 1;

    for (i = 0; i < count; ++i) {
        int x;
        int y;
        int w;
        int h;
        const PR_Command *cmd;

        cmd = &commands[i];
        if (pr_validate_frame_desc(&cmd->u.blit.source) != 0) {
            continue;
        }

        local_policy.filter_mode = cmd->u.blit.filter_mode;
        x = pr_fixed_to_int_floor(cmd->u.blit.x);
        y = pr_fixed_to_int_floor(cmd->u.blit.y);
        w = pr_fixed_to_int_ceil(cmd->u.blit.w);
        h = pr_fixed_to_int_ceil(cmd->u.blit.h);

        pr_draw_frame_region(target,
                             &cmd->u.blit.source,
                             &local_policy,
                             x,
                             y,
                             w,
                             h,
                             cmd->u.blit.modulate,
                             clip_rect);
    }
}

static void pr_execute_command_batch(PR_Presenter *presenter,
                                     PR_TargetDesc *target,
                                     const PR_Command *commands,
                                     int count)
{
    if (!presenter || !target || !commands || count <= 0) {
        return;
    }

    switch (commands[0].kind) {
        case PR_CMD_CLEAR:
            pr_execute_clear_batch(presenter, target, commands, count);
            break;

        case PR_CMD_FILL_RECT:
            pr_execute_fill_rect_batch(presenter, target, commands, count);
            break;

        case PR_CMD_FRAME_RECT:
            pr_execute_frame_rect_batch(presenter, target, commands, count);
            break;

        case PR_CMD_LINE:
            pr_execute_line_batch(presenter, target, commands, count);
            break;

        case PR_CMD_BLIT:
            pr_execute_blit_batch(presenter, target, commands, count);
            break;

        default:
            break;
    }
}

static void pr_execute_command_batch_clipped(PR_Presenter *presenter,
                                             PR_TargetDesc *target,
                                             const PR_Command *commands,
                                             int count,
                                             const PR_RectI *clip_rect)
{
    if (!presenter || !target || !commands || count <= 0) {
        return;
    }

    switch (commands[0].kind) {
        case PR_CMD_CLEAR:
            pr_execute_clear_batch_clipped(target, commands, count, clip_rect);
            break;

        case PR_CMD_FILL_RECT:
            pr_execute_fill_rect_batch_clipped(target, commands, count, clip_rect);
            break;

        case PR_CMD_FRAME_RECT:
            pr_execute_frame_rect_batch_clipped(target, commands, count, clip_rect);
            break;

        case PR_CMD_LINE:
            pr_execute_line_batch_clipped(target, commands, count, clip_rect);
            break;

        case PR_CMD_BLIT:
            pr_execute_blit_batch_clipped(presenter, target, commands, count, clip_rect);
            break;

        default:
            break;
    }
}

static int pr_try_execute_commands_tiled(PR_Presenter *presenter,
                                         PR_TargetDesc *target,
                                         const PR_CommandList *commands)
{
    PR_CommandIndexBin *bins;
    PR_Command *tile_commands;
    int tiles_x;
    int tiles_y;
    int tile_count;
    int max_bin_count;
    int i;
    int rc;

    if (!presenter || !target || !commands || !commands->items || commands->count <= 0) {
        return 0;
    }
    if (!pr_presenter_should_bin_commands_by_tile(presenter, commands)) {
        return 0;
    }

    bins = (PR_CommandIndexBin *)0;
    tiles_x = 0;
    tiles_y = 0;
    rc = pr_build_command_tile_bins(presenter, commands, &bins, &tiles_x, &tiles_y);
    if (rc != PR_OK) {
        return 0;
    }

    tile_count = tiles_x * tiles_y;
    max_bin_count = 0;
    for (i = 0; i < tile_count; ++i) {
        if (bins[i].count > max_bin_count) {
            max_bin_count = bins[i].count;
        }
    }
    if (max_bin_count <= 0) {
        pr_command_bins_destroy(bins, tile_count);
        return 1;
    }

    tile_commands = (PR_Command *)malloc((size_t)max_bin_count * sizeof(PR_Command));
    if (!tile_commands) {
        pr_command_bins_destroy(bins, tile_count);
        return 0;
    }

    for (i = 0; i < commands->count; ++i) {
        pr_dirty_add_command(presenter, &commands->items[i]);
    }

    for (i = 0; i < tile_count; ++i) {
        int j;
        int start;
        int tx;
        int ty;
        PR_RectI tile_rect;
        PR_CommandIndexBin *bin;

        bin = &bins[i];
        if (bin->count <= 0) {
            continue;
        }

        tx = i % tiles_x;
        ty = i / tiles_x;
        pr_recti_make_tile(presenter, tx, ty, &tile_rect);
        for (j = 0; j < bin->count; ++j) {
            tile_commands[j] = commands->items[bin->indices[j]];
        }

        start = 0;
        while (start < bin->count) {
            int batch_count;
            const PR_Command *seed;

            seed = &tile_commands[start];
            batch_count = 1;
            while ((start + batch_count) < bin->count &&
                   pr_command_batch_key_compatible(seed, &tile_commands[start + batch_count])) {
                batch_count += 1;
            }

            pr_execute_command_batch_clipped(presenter,
                                             target,
                                             &tile_commands[start],
                                             batch_count,
                                             &tile_rect);
            start += batch_count;
        }
    }

    free(tile_commands);
    pr_command_bins_destroy(bins, tile_count);
    return 1;
}

static void pr_execute_commands(PR_Presenter *presenter,
                                PR_TargetDesc *target,
                                const PR_CommandList *commands)
{
    PR_CommandBatchDesc *batches;
    int batch_total;
    int rc;
    int i;

    if (!target || !commands || !commands->items || commands->count <= 0) {
        return;
    }

    if (pr_try_execute_commands_tiled(presenter, target, commands)) {
        return;
    }

    batch_total = 0;
    rc = pr_command_list_build_batches(commands,
                                       (PR_CommandBatchDesc *)0,
                                       0,
                                       &batch_total);
    if (rc != PR_OK || batch_total <= 0) {
        for (i = 0; i < commands->count; ++i) {
            pr_execute_command_batch(presenter, target, &commands->items[i], 1);
        }
        return;
    }

    batches = (PR_CommandBatchDesc *)malloc((size_t)batch_total * sizeof(PR_CommandBatchDesc));
    if (!batches) {
        for (i = 0; i < commands->count; ++i) {
            pr_execute_command_batch(presenter, target, &commands->items[i], 1);
        }
        return;
    }

    rc = pr_command_list_build_batches(commands,
                                       batches,
                                       batch_total,
                                       &batch_total);
    if (rc != PR_OK) {
        free(batches);
        for (i = 0; i < commands->count; ++i) {
            pr_execute_command_batch(presenter, target, &commands->items[i], 1);
        }
        return;
    }

    for (i = 0; i < batch_total; ++i) {
        pr_execute_command_batch(presenter,
                                 target,
                                 &commands->items[batches[i].first_index],
                                 batches[i].count);
    }

    free(batches);
}

void pr_compose_stage_ex(PR_Presenter *presenter,
                         const PR_FrameDesc *source,
                         const PR_CommandList *commands,
                         unsigned int flags)
{
    PR_Viewport vp;

    if (!presenter) {
        return;
    }

    pr_presenter_clear_dirty(presenter);

    if ((flags & PR_PRESENT_KEEP_STAGE) == 0u) {
        pr_stage_fill(&presenter->stage, presenter->policy.clear_color);
        pr_presenter_add_dirty_box(presenter,
                                   0,
                                   0,
                                   presenter->stage.width,
                                   presenter->stage.height);
    }

    if (source) {
        pr_compute_viewport(source, &presenter->stage, &presenter->policy, &vp);

        pr_presenter_draw_frame(presenter,
                                &presenter->stage,
                                source,
                                &presenter->policy,
                                vp.x,
                                vp.y,
                                vp.w,
                                vp.h,
                                0xFFFFFFFFu);
        pr_presenter_add_dirty_box(presenter, vp.x, vp.y, vp.w, vp.h);
    }

    pr_execute_commands(presenter, &presenter->stage, commands);
}

int pr_presenter_create(PR_Presenter **out_presenter, const PR_PresenterDesc *desc)
{
    PR_Presenter *presenter;
    const PR_BackendOps *ops;
    PR_OutputPolicy policy;
    PR_TargetDesc stage;
    void *stage_pixels;
    int width;
    int height;
    int rc;

    if (!out_presenter || !desc) {
        return PR_ERR_INVALID_ARG;
    }

    *out_presenter = (PR_Presenter *)0;

    if (!pr_backend_matches_surface(desc->backend_kind, &desc->surface)) {
        return PR_ERR_PLATFORM;
    }
    if (pr_validate_native_surface(desc->backend_kind, &desc->surface) != 0) {
        return PR_ERR_PLATFORM;
    }
    if (!pr_backend_is_available_internal(desc->backend_kind)) {
        return PR_ERR_UNSUPPORTED;
    }

    ops = pr_select_backend(desc->backend_kind);
    if (!ops) {
        return PR_ERR_UNSUPPORTED;
    }

    presenter = (PR_Presenter *)calloc(1u, sizeof(PR_Presenter));
    if (!presenter) {
        return PR_ERR_OOM;
    }

    presenter->backend_kind = desc->backend_kind;
    presenter->surface = desc->surface;
    policy = desc->policy;
    pr_sanitize_output_policy(&policy);
    presenter->policy = policy;
    pr_postfx_desc_default(&presenter->postfx);
    presenter->ops = ops;
    presenter->tile_width = (desc->tile_width > 0) ? desc->tile_width : 64;
    presenter->tile_height = (desc->tile_height > 0) ? desc->tile_height : 64;
    pr_fill_backend_caps(desc->backend_kind, &presenter->caps);

    width = desc->output_width;
    height = desc->output_height;

    if (width <= 0 || height <= 0) {
        if (desc->surface.platform == PR_PLATFORM_MEMORY) {
            width = desc->surface.handle.memory.width;
            height = desc->surface.handle.memory.height;
        }
    }

    if (width <= 0 || height <= 0) {
        free(presenter);
        return PR_ERR_INVALID_ARG;
    }

    if (desc->backend_kind == PR_BACKEND_MEMORY &&
        desc->surface.platform == PR_PLATFORM_MEMORY &&
        (width != desc->surface.handle.memory.width ||
         height != desc->surface.handle.memory.height)) {
        free(presenter);
        return PR_ERR_INVALID_ARG;
    }

    rc = pr_allocate_stage(width, height, &stage, &stage_pixels);
    if (rc != PR_OK) {
        free(presenter);
        return rc;
    }

    presenter->stage = stage;
    presenter->stage_pixels = stage_pixels;
    pr_presenter_clear_dirty(presenter);

    if (presenter->ops->create) {
        rc = presenter->ops->create(presenter);
        if (rc != PR_OK) {
            free(presenter->stage_pixels);
            free(presenter);
            return rc;
        }
    }

    if (presenter->ops->resize) {
        rc = presenter->ops->resize(presenter, width, height);
        if (rc != PR_OK) {
            if (presenter->ops->destroy) {
                presenter->ops->destroy(presenter);
            }
            free(presenter->stage_pixels);
            free(presenter);
            return rc;
        }
    }

    *out_presenter = presenter;
    return PR_OK;
}

void pr_presenter_destroy(PR_Presenter *presenter)
{
    if (!presenter) {
        return;
    }

    if (presenter->ops && presenter->ops->destroy) {
        presenter->ops->destroy(presenter);
    }

    if (presenter->stage_pixels) {
        free(presenter->stage_pixels);
    }

    free(presenter);
}

int pr_presenter_resize(PR_Presenter *presenter, int output_width, int output_height)
{
    PR_TargetDesc new_stage;
    void *new_pixels;
    int stage_changed;
    int rc;

    if (!presenter || output_width <= 0 || output_height <= 0) {
        return PR_ERR_INVALID_ARG;
    }

    if (presenter->backend_kind == PR_BACKEND_MEMORY &&
        presenter->surface.platform == PR_PLATFORM_MEMORY &&
        (output_width != presenter->surface.handle.memory.width ||
         output_height != presenter->surface.handle.memory.height)) {
        return PR_ERR_INVALID_ARG;
    }

    stage_changed = 0;
    new_pixels = (void *)0;
    memset(&new_stage, 0, sizeof(new_stage));

    if (presenter->stage.width != output_width ||
        presenter->stage.height != output_height) {
        rc = pr_allocate_stage(output_width, output_height, &new_stage, &new_pixels);
        if (rc != PR_OK) {
            return rc;
        }
        stage_changed = 1;
    }

    if (presenter->ops && presenter->ops->resize) {
        rc = presenter->ops->resize(presenter, output_width, output_height);
        if (rc != PR_OK) {
            if (new_pixels) {
                free(new_pixels);
            }
            return rc;
        }
    }

    if (stage_changed) {
        if (presenter->stage_pixels) {
            free(presenter->stage_pixels);
        }
        presenter->stage = new_stage;
        presenter->stage_pixels = new_pixels;
    }

    pr_presenter_clear_dirty(presenter);
    return PR_OK;
}

int pr_presenter_set_policy(PR_Presenter *presenter, const PR_OutputPolicy *policy)
{
    PR_OutputPolicy sanitized;

    if (!presenter || !policy) {
        return PR_ERR_INVALID_ARG;
    }

    sanitized = *policy;
    pr_sanitize_output_policy(&sanitized);
    presenter->policy = sanitized;
    return PR_OK;
}

void pr_presenter_get_policy(PR_Presenter *presenter, PR_OutputPolicy *out_policy)
{
    if (!presenter || !out_policy) {
        return;
    }

    *out_policy = presenter->policy;
}

void pr_presenter_get_caps(PR_Presenter *presenter, PR_BackendCaps *out_caps)
{
    if (!presenter || !out_caps) {
        return;
    }

    *out_caps = presenter->caps;
}

int pr_presenter_set_postfx(PR_Presenter *presenter, const PR_PostFXDesc *postfx)
{
    PR_PostFXDesc sanitized;

    if (!presenter || !postfx) {
        return PR_ERR_INVALID_ARG;
    }

    sanitized = *postfx;
    pr_sanitize_postfx_desc(&sanitized);
    presenter->postfx = sanitized;
    return PR_OK;
}

void pr_presenter_get_postfx(PR_Presenter *presenter, PR_PostFXDesc *out_postfx)
{
    if (!presenter || !out_postfx) {
        return;
    }

    *out_postfx = presenter->postfx;
}

void pr_presenter_get_dirty_rect(PR_Presenter *presenter,
                                 PR_RectI *out_rect,
                                 int *out_valid)
{
    if (!presenter) {
        return;
    }

    if (out_rect) {
        *out_rect = presenter->dirty_rect;
    }
    if (out_valid) {
        *out_valid = presenter->dirty_valid;
    }
}

int pr_presenter_get_dirty_rect_count(PR_Presenter *presenter)
{
    if (!presenter || !presenter->dirty_valid) {
        return 0;
    }

    return presenter->dirty_count;
}

int pr_presenter_get_dirty_rect_at(PR_Presenter *presenter,
                                   int index,
                                   PR_RectI *out_rect)
{
    if (!presenter || !out_rect || !presenter->dirty_valid) {
        return 0;
    }
    if (index < 0 || index >= presenter->dirty_count) {
        return 0;
    }

    *out_rect = presenter->dirty_rects[index];
    return 1;
}

void pr_presenter_get_stage_frame(PR_Presenter *presenter,
                                  PR_FrameDesc *out_stage_frame)
{
    if (!presenter || !out_stage_frame) {
        return;
    }

    out_stage_frame->pixels = presenter->stage.pixels;
    out_stage_frame->width = presenter->stage.width;
    out_stage_frame->height = presenter->stage.height;
    out_stage_frame->stride_bytes = presenter->stage.stride_bytes;
    out_stage_frame->format = presenter->stage.format;
}

int pr_presenter_set_tile_size(PR_Presenter *presenter,
                               int tile_width,
                               int tile_height)
{
    if (!presenter || tile_width <= 0 || tile_height <= 0) {
        return PR_ERR_INVALID_ARG;
    }

    presenter->tile_width = tile_width;
    presenter->tile_height = tile_height;
    pr_presenter_rebuild_dirty_tiles(presenter);
    return PR_OK;
}

void pr_presenter_get_tile_size(PR_Presenter *presenter,
                                int *out_tile_width,
                                int *out_tile_height)
{
    if (!presenter) {
        return;
    }

    if (out_tile_width) {
        *out_tile_width = presenter->tile_width;
    }
    if (out_tile_height) {
        *out_tile_height = presenter->tile_height;
    }
}

int pr_presenter_get_dirty_tile_count(PR_Presenter *presenter)
{
    if (!presenter || !presenter->dirty_valid) {
        return 0;
    }

    return presenter->dirty_tile_count;
}

int pr_presenter_get_dirty_tile_rect_at(PR_Presenter *presenter,
                                        int index,
                                        PR_RectI *out_rect)
{
    if (!presenter || !out_rect || !presenter->dirty_valid) {
        return 0;
    }
    if (index < 0 || index >= presenter->dirty_tile_count) {
        return 0;
    }

    *out_rect = presenter->dirty_tiles[index];
    return 1;
}

int pr_presenter_present(PR_Presenter *presenter,
                         const PR_FrameDesc *source,
                         const PR_CommandList *commands)
{
    return pr_presenter_present_ex(presenter,
                                   source,
                                   commands,
                                   PR_PRESENT_DEFAULT);
}

int pr_presenter_present_ex(PR_Presenter *presenter,
                            const PR_FrameDesc *source,
                            const PR_CommandList *commands,
                            unsigned int flags)
{
    int i;
    int rc;

    if (!presenter) {
        return PR_ERR_INVALID_ARG;
    }
    if (source && pr_validate_frame_desc(source) != 0) {
        return PR_ERR_INVALID_ARG;
    }
    if (commands && commands->count < 0) {
        return PR_ERR_INVALID_ARG;
    }
    if (commands && commands->count > 0 && !commands->items) {
        return PR_ERR_INVALID_ARG;
    }

    pr_compose_stage_ex(presenter, source, commands, flags);

    if ((flags & PR_PRESENT_COMPOSE_ONLY) != 0u) {
        return PR_OK;
    }

    if (!presenter->dirty_valid) {
        return PR_OK;
    }

    if (!presenter->ops || !presenter->ops->present) {
        return PR_ERR_UNSUPPORTED;
    }

    if (presenter->dirty_count > 0) {
        if (presenter->ops->present_regions) {
            if (pr_presenter_should_present_tiles(presenter)) {
                return presenter->ops->present_regions(presenter,
                                                       &presenter->stage,
                                                       presenter->dirty_tiles,
                                                       presenter->dirty_tile_count);
            }

            return presenter->ops->present_regions(presenter,
                                                   &presenter->stage,
                                                   presenter->dirty_rects,
                                                   presenter->dirty_count);
        }

        if (presenter->ops->present_region) {
            if (pr_presenter_should_present_tiles(presenter)) {
                for (i = 0; i < presenter->dirty_tile_count; ++i) {
                    rc = presenter->ops->present_region(presenter,
                                                        &presenter->stage,
                                                        &presenter->dirty_tiles[i]);
                    if (rc != PR_OK) {
                        return rc;
                    }
                }
                return PR_OK;
            }

            for (i = 0; i < presenter->dirty_count; ++i) {
                rc = presenter->ops->present_region(presenter,
                                                    &presenter->stage,
                                                    &presenter->dirty_rects[i]);
                if (rc != PR_OK) {
                    return rc;
                }
            }
            return PR_OK;
        }
    }

    return presenter->ops->present(presenter, &presenter->stage);
}
