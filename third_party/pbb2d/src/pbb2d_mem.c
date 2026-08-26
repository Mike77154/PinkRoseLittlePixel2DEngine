#include "pbb2d_mem.h"

#if !defined(PBB2D_MEMZERO) && !defined(PBB2D_MEMCOPY) && !defined(PBB2D_MEMSET) && !PBB2D_USE_LIBC_MEM
void pbb2d_memzero(void *ptr, size_t size_bytes)
{
    unsigned char *p;
    size_t i;

    if (ptr == 0) {
        return;
    }
    p = (unsigned char *)ptr;
    for (i = 0; i < size_bytes; ++i) {
        p[i] = 0;
    }
}

void pbb2d_memcopy(void *dst, const void *src, size_t size_bytes)
{
    unsigned char *d;
    const unsigned char *s;
    size_t i;

    if (dst == 0 || src == 0 || size_bytes == 0) {
        return;
    }
    d = (unsigned char *)dst;
    s = (const unsigned char *)src;
    if (d < s) {
        for (i = 0; i < size_bytes; ++i) {
            d[i] = s[i];
        }
    } else if (d > s) {
        i = size_bytes;
        while (i > 0) {
            --i;
            d[i] = s[i];
        }
    }
}

void pbb2d_memset(void *ptr, int value, size_t size_bytes)
{
    unsigned char *p;
    unsigned char v;
    size_t i;

    if (ptr == 0) {
        return;
    }
    p = (unsigned char *)ptr;
    v = (unsigned char)value;
    for (i = 0; i < size_bytes; ++i) {
        p[i] = v;
    }
}
#else
typedef int pbb2d_mem_translation_unit_anchor;
#endif
