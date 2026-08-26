#ifndef REND_CONSOLE_WAVE2_PIXELS_H
#define REND_CONSOLE_WAVE2_PIXELS_H

#include "rend_console_wave1_pixels.h"

#ifndef REN__UNUSED_FN
#  if defined(__GNUC__) || defined(__clang__)
#    define REN__UNUSED_FN __attribute__((unused))
#  else
#    define REN__UNUSED_FN
#  endif
#endif

static REN__UNUSED_FN unsigned short ren__wave2_bgra_to_psx1555(const unsigned char *px)
{
    unsigned long b = (unsigned long)px[0];
    unsigned long g = (unsigned long)px[1];
    unsigned long r = (unsigned long)px[2];
    unsigned long a = (unsigned long)px[3];
    return (unsigned short)((((a >= 128u) ? 1u : 0u) << 15) |
                            ((b >> 3) << 10) |
                            ((g >> 3) << 5) |
                            (r >> 3));
}

static REN__UNUSED_FN void ren__wave2_blit_view_psx1555(unsigned short *dst,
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
            dst_row[x] = ren__wave2_bgra_to_psx1555(src_px);
        }
    }
}

static REN__UNUSED_FN int ren__wave2_next_pow2(int value)
{
    int out;
    if (value <= 1)
        return 1;
    out = 1;
    while (out < value && out < 2048)
        out <<= 1;
    return out;
}

#endif /* REND_CONSOLE_WAVE2_PIXELS_H */
