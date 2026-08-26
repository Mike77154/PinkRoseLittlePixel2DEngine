#ifndef GR_CONSOLE_NATIVE_WAVE2_PRIV_H
#define GR_CONSOLE_NATIVE_WAVE2_PRIV_H

#include "gr_console_native_wave1_priv.h"
#include "gr_console_native_wave2.h"

#ifndef GR__UNUSED_FN
#  if defined(__GNUC__) || defined(__clang__)
#    define GR__UNUSED_FN __attribute__((unused))
#  else
#    define GR__UNUSED_FN
#  endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

static GR__UNUSED_FN unsigned short gr__wave2_abgr_to_psx1555(gr_unum pixel)
{
    unsigned long r = (unsigned long)(pixel & 0xFFu);
    unsigned long g = (unsigned long)((pixel >> 8) & 0xFFu);
    unsigned long b = (unsigned long)((pixel >> 16) & 0xFFu);
    unsigned long a = (unsigned long)((pixel >> 24) & 0xFFu);
    return (unsigned short)((((a >= 128u) ? 1u : 0u) << 15) |
                            ((b >> 3) << 10) |
                            ((g >> 3) << 5) |
                            (r >> 3));
}

static GR__UNUSED_FN void gr__wave2_blit_scale_psx1555(unsigned short *dst,
                                         int dst_w,
                                         int dst_h,
                                         int dst_stride_pixels,
                                         const gr_unum *src,
                                         int src_w,
                                         int src_h,
                                         int src_stride_pixels)
{
    int x, y;
    if (!dst || !src || dst_w <= 0 || dst_h <= 0 || src_w <= 0 || src_h <= 0)
        return;

    for (y = 0; y < dst_h; ++y) {
        int sy = (y * src_h) / dst_h;
        unsigned short *dst_row = dst + (long)y * (long)dst_stride_pixels;
        const gr_unum *src_row = src + (long)sy * (long)src_stride_pixels;
        for (x = 0; x < dst_w; ++x) {
            int sx = (x * src_w) / dst_w;
            dst_row[x] = gr__wave2_abgr_to_psx1555(src_row[sx]);
        }
    }
}

static GR__UNUSED_FN int gr__wave2_next_pow2(int value)
{
    int out;
    if (value <= 1)
        return 1;
    out = 1;
    while (out < value && out < 2048)
        out <<= 1;
    return out;
}

#ifdef __cplusplus
}
#endif

#endif /* GR_CONSOLE_NATIVE_WAVE2_PRIV_H */
