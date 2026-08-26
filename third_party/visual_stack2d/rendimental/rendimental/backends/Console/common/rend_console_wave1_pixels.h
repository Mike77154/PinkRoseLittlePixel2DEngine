#ifndef REND_CONSOLE_WAVE1_PIXELS_H
#define REND_CONSOLE_WAVE1_PIXELS_H

#include "../../../rendimental_backend.h"

#ifndef REN__UNUSED_FN
#  if defined(__GNUC__) || defined(__clang__)
#    define REN__UNUSED_FN __attribute__((unused))
#  else
#    define REN__UNUSED_FN
#  endif
#endif

static REN__UNUSED_FN unsigned short ren__wave1_bgra_to_rgb565(const unsigned char *px)
{
    unsigned long b = (unsigned long)px[0];
    unsigned long g = (unsigned long)px[1];
    unsigned long r = (unsigned long)px[2];
    return (unsigned short)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

static REN__UNUSED_FN unsigned short ren__wave1_bgra_to_rgba5551(const unsigned char *px)
{
    unsigned long b = (unsigned long)px[0];
    unsigned long g = (unsigned long)px[1];
    unsigned long r = (unsigned long)px[2];
    unsigned long a = (unsigned long)px[3];
    return (unsigned short)(((r >> 3) << 11) |
                            ((g >> 3) << 6) |
                            ((b >> 3) << 1) |
                            ((a >= 128u) ? 1u : 0u));
}

static REN__UNUSED_FN void ren__wave1_blit_view_rgb565(unsigned short *dst,
                                        int dst_w,
                                        int dst_h,
                                        int dst_stride_pixels,
                                        const Ren_SoftFB_View *view)
{
    int x, y;
    if (!dst || !view || !view->pixels_bgra || dst_w <= 0 || dst_h <= 0 ||
        view->width <= 0 || view->height <= 0 || view->stride_bytes <= 0)
        return;

    for (y = 0; y < dst_h; ++y) {
        int sy = (y * view->height) / dst_h;
        const unsigned char *src_row = (const unsigned char*)view->pixels_bgra + (long)sy * (long)view->stride_bytes;
        unsigned short *dst_row = dst + (long)y * (long)dst_stride_pixels;
        for (x = 0; x < dst_w; ++x) {
            int sx = (x * view->width) / dst_w;
            const unsigned char *src_px = src_row + (long)sx * 4L;
            dst_row[x] = ren__wave1_bgra_to_rgb565(src_px);
        }
    }
}

static REN__UNUSED_FN void ren__wave1_blit_view_rgba5551(unsigned short *dst,
                                          int dst_w,
                                          int dst_h,
                                          int dst_stride_pixels,
                                          const Ren_SoftFB_View *view)
{
    int x, y;
    if (!dst || !view || !view->pixels_bgra || dst_w <= 0 || dst_h <= 0 ||
        view->width <= 0 || view->height <= 0 || view->stride_bytes <= 0)
        return;

    for (y = 0; y < dst_h; ++y) {
        int sy = (y * view->height) / dst_h;
        const unsigned char *src_row = (const unsigned char*)view->pixels_bgra + (long)sy * (long)view->stride_bytes;
        unsigned short *dst_row = dst + (long)y * (long)dst_stride_pixels;
        for (x = 0; x < dst_w; ++x) {
            int sx = (x * view->width) / dst_w;
            const unsigned char *src_px = src_row + (long)sx * 4L;
            dst_row[x] = ren__wave1_bgra_to_rgba5551(src_px);
        }
    }
}

#endif /* REND_CONSOLE_WAVE1_PIXELS_H */
