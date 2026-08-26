#include "presenter_utils.h"

void convert_00RRGGBB_to_BGRA32(unsigned long *dst_aarrggbb,
                                const GFX_Color *src_00rrggbb,
                                int w,
                                int h)
{
    int i;
    int n;

    if (!dst_aarrggbb || !src_00rrggbb || w <= 0 || h <= 0) {
        return;
    }

    n = w * h;
    for (i = 0; i < n; ++i) {
        unsigned long c;

        c = (unsigned long)src_00rrggbb[i];
        dst_aarrggbb[i] = 0xFF000000ul | (c & 0x00FFFFFFul);
    }
}
