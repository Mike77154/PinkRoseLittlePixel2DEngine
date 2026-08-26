#ifndef REND_CONSOLE_WAVE2_PSX_H
#define REND_CONSOLE_WAVE2_PSX_H

static unsigned short ren__wave2_bgra_to_psx1555(unsigned long pixel)
{
    unsigned int b = (unsigned int)(pixel & 0xFFu);
    unsigned int g = (unsigned int)((pixel >> 8) & 0xFFu);
    unsigned int r = (unsigned int)((pixel >> 16) & 0xFFu);
    unsigned int a = (unsigned int)((pixel >> 24) & 0xFFu);
    return (unsigned short)(((a >= 0x80u) ? 0x8000u : 0x0000u) |
                            ((b >> 3) << 10) |
                            ((g >> 3) << 5) |
                            (r >> 3));
}

static void ren__wave2_blit_view_psx1555(unsigned short *dst,
                                         int dst_w,
                                         int dst_h,
                                         int dst_stride,
                                         const Ren_SoftFB_View *view)
{
    int y;
    const unsigned char *src_base = (const unsigned char*)view->pixels_bgra;
    for (y = 0; y < dst_h; ++y) {
        int sy = (y * view->height) / dst_h;
        const unsigned long *row = (const unsigned long*)(const void*)(src_base + sy * view->stride_bytes);
        int x;
        for (x = 0; x < dst_w; ++x) {
            int sx = (x * view->width) / dst_w;
            dst[y * dst_stride + x] = ren__wave2_bgra_to_psx1555(row[sx]);
        }
    }
}

#endif /* REND_CONSOLE_WAVE2_PSX_H */
