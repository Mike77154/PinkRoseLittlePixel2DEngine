#ifndef GK_COMMON_H
#define GK_COMMON_H

#include "gk_types.h"

void gk_zero(void *ptr, unsigned long size);
void gk_copy_text(char *dst, unsigned long dst_size, const char *src);
int  gk_text_eq(const char *a, const char *b);
int  gk_text_empty(const char *s);

#endif
