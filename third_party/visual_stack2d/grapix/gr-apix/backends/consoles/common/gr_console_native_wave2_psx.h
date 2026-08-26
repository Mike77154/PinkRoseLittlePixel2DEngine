#ifndef GR_CONSOLE_NATIVE_WAVE2_PSX_H
#define GR_CONSOLE_NATIVE_WAVE2_PSX_H

static unsigned short gr__wave2_abgr_to_psx1555(gr_unum pixel)
{
    unsigned int a = (unsigned int)((pixel >> 24) & 0xFFu);
    unsigned int b = (unsigned int)((pixel >> 16) & 0xFFu);
    unsigned int g = (unsigned int)((pixel >> 8) & 0xFFu);
    unsigned int r = (unsigned int)(pixel & 0xFFu);
    return (unsigned short)(((a >= 0x80u) ? 0x8000u : 0x0000u) |
                            ((b >> 3) << 10) |
                            ((g >> 3) << 5) |
                            (r >> 3));
}

static void gr__wave2_blit_scale_psx1555(unsigned short *dst,
                                         int dst_w,
                                         int dst_h,
                                         int dst_stride,
                                         const gr_unum *src,
                                         int src_w,
                                         int src_h,
                                         int src_stride)
{
    int y;
    for (y = 0; y < dst_h; ++y) {
        int sy = (y * src_h) / dst_h;
        int x;
        for (x = 0; x < dst_w; ++x) {
            int sx = (x * src_w) / dst_w;
            dst[y * dst_stride + x] = gr__wave2_abgr_to_psx1555(src[sy * src_stride + sx]);
        }
    }
}

#endif /* GR_CONSOLE_NATIVE_WAVE2_PSX_H */
