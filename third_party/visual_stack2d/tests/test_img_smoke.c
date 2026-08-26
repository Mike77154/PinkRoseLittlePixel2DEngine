#include <string.h>

#include "phase3_test_common.h"
#include "img.h"

int main(void)
{
    unsigned char dst_pixels[8 * 8 * 4];
    unsigned char src_pixels[2 * 2 * 4];
    IMG_Surface dst;
    IMG_Surface src;
    IMG_Rect rect;
    unsigned long rgba;

    memset(dst_pixels, 0, sizeof(dst_pixels));
    memset(src_pixels, 0, sizeof(src_pixels));
    img_surface_reset(&dst);
    img_surface_reset(&src);

    TEST_ASSERT(img_surface_bind(&dst,
                                 dst_pixels,
                                 (unsigned long)sizeof(dst_pixels),
                                 8,
                                 8,
                                 IMG_FMT_RGBA8888,
                                 (void*)0,
                                 (void*)0) == IMG_OK);
    TEST_ASSERT(img_surface_bind(&src,
                                 src_pixels,
                                 (unsigned long)sizeof(src_pixels),
                                 2,
                                 2,
                                 IMG_FMT_RGBA8888,
                                 (void*)0,
                                 (void*)0) == IMG_OK);

    TEST_ASSERT(img_clear(&dst, IMG_RGBA(0, 0, 0, 255)) == IMG_OK);
    TEST_ASSERT(img_write_pixel(&src, 0, 0, IMG_RGBA(255, 0, 0, 255), IMG_BLEND_COPY) == IMG_OK);
    TEST_ASSERT(img_write_pixel(&src, 1, 0, IMG_RGBA(0, 255, 0, 255), IMG_BLEND_COPY) == IMG_OK);
    TEST_ASSERT(img_write_pixel(&src, 0, 1, IMG_RGBA(0, 0, 255, 255), IMG_BLEND_COPY) == IMG_OK);
    TEST_ASSERT(img_write_pixel(&src, 1, 1, IMG_RGBA(255, 255, 0, 255), IMG_BLEND_COPY) == IMG_OK);

    img_rect_make(&rect, 2, 2, 3, 3);
    TEST_ASSERT(img_fill_rect(&dst, &rect, IMG_RGBA(30, 40, 50, 255)) == IMG_OK);
    TEST_ASSERT(img_read_pixel(&dst, 3, 3, &rgba) == IMG_OK);
    TEST_ASSERT_EQ_ULONG(IMG_RGBA(30, 40, 50, 255), rgba);

    TEST_ASSERT(img_blit(&dst, 0, 0, &src, (const IMG_Rect*)0, IMG_BLEND_COPY) == IMG_OK);
    TEST_ASSERT(img_read_pixel(&dst, 0, 0, &rgba) == IMG_OK);
    TEST_ASSERT_EQ_ULONG(IMG_RGBA(255, 0, 0, 255), rgba);
    TEST_ASSERT(img_read_pixel(&dst, 1, 1, &rgba) == IMG_OK);
    TEST_ASSERT_EQ_ULONG(IMG_RGBA(255, 255, 0, 255), rgba);

    phase3_test_pass("img smoke");
    return 0;
}
