#ifndef PRESENTER_UTILS_H
#define PRESENTER_UTILS_H

#include "include/presentators/pr_types.h"

#ifndef PR_GFX_COLOR_DEFINED
#define PR_GFX_COLOR_DEFINED 1
typedef pr_u32 GFX_Color;
#endif

void convert_00RRGGBB_to_BGRA32(unsigned long *dst_aarrggbb,
                                const GFX_Color *src_00rrggbb,
                                int w,
                                int h);

#endif
