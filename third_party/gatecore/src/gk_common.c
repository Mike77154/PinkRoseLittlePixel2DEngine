#include "gk_common.h"

void gk_zero(void *ptr, unsigned long size)
{
    unsigned char *p;
    unsigned long i;
    p = (unsigned char *)ptr;
    for (i = 0; i < size; ++i) p[i] = 0u;
}

void gk_copy_text(char *dst, unsigned long dst_size, const char *src)
{
    unsigned long i;
    if (dst == 0 || dst_size == 0u) return;
    if (src == 0) src = "";
    i = 0u;
    while (i + 1u < dst_size && src[i] != '\0') {
        dst[i] = src[i];
        ++i;
    }
    dst[i] = '\0';
}

int gk_text_eq(const char *a, const char *b)
{
    unsigned long i;
    if (a == 0) a = "";
    if (b == 0) b = "";
    i = 0u;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) return GK_FALSE;
        ++i;
    }
    return (a[i] == b[i]) ? GK_TRUE : GK_FALSE;
}

int gk_text_empty(const char *s)
{
    return (s == 0 || s[0] == '\0') ? GK_TRUE : GK_FALSE;
}
