#include "../include/presentators/pr_surface.h"

#include <stddef.h>

static int pr_surface_pixel_format_bytes(PR_PixelFormat format)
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

static int pr_surface_validate_rect(const PR_RectI *rect, int width, int height)
{
    if (!rect || width <= 0 || height <= 0) {
        return -1;
    }
    if (rect->x < 0 || rect->y < 0 || rect->w <= 0 || rect->h <= 0) {
        return -1;
    }
    if (rect->x > width - rect->w) {
        return -1;
    }
    if (rect->y > height - rect->h) {
        return -1;
    }

    return 0;
}

int pr_frame_desc_subrect(const PR_FrameDesc *source,
                          const PR_RectI *rect,
                          PR_FrameDesc *out_subframe)
{
    int bytes_per_pixel;
    const pr_u8 *base;

    if (!source || !out_subframe || !source->pixels) {
        return -1;
    }

    if (!rect) {
        *out_subframe = *source;
        return 0;
    }

    bytes_per_pixel = pr_surface_pixel_format_bytes(source->format);
    if (bytes_per_pixel <= 0) {
        return -1;
    }
    if (source->width <= 0 || source->height <= 0 || source->stride_bytes < (source->width * bytes_per_pixel)) {
        return -1;
    }
    if (pr_surface_validate_rect(rect, source->width, source->height) != 0) {
        return -1;
    }

    base = (const pr_u8 *)source->pixels;
    out_subframe->pixels = base + ((size_t)rect->y * (size_t)source->stride_bytes) +
                           ((size_t)rect->x * (size_t)bytes_per_pixel);
    out_subframe->width = rect->w;
    out_subframe->height = rect->h;
    out_subframe->stride_bytes = source->stride_bytes;
    out_subframe->format = source->format;
    return 0;
}

int pr_target_desc_subrect(PR_TargetDesc *target,
                           const PR_RectI *rect,
                           PR_TargetDesc *out_subtarget)
{
    int bytes_per_pixel;
    pr_u8 *base;

    if (!target || !out_subtarget || !target->pixels) {
        return -1;
    }

    if (!rect) {
        *out_subtarget = *target;
        return 0;
    }

    bytes_per_pixel = pr_surface_pixel_format_bytes(target->format);
    if (bytes_per_pixel <= 0) {
        return -1;
    }
    if (target->width <= 0 || target->height <= 0 || target->stride_bytes < (target->width * bytes_per_pixel)) {
        return -1;
    }
    if (pr_surface_validate_rect(rect, target->width, target->height) != 0) {
        return -1;
    }

    base = (pr_u8 *)target->pixels;
    out_subtarget->pixels = base + ((size_t)rect->y * (size_t)target->stride_bytes) +
                            ((size_t)rect->x * (size_t)bytes_per_pixel);
    out_subtarget->width = rect->w;
    out_subtarget->height = rect->h;
    out_subtarget->stride_bytes = target->stride_bytes;
    out_subtarget->format = target->format;
    return 0;
}
