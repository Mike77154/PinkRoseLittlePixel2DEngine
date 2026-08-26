#ifndef GV2D_FIXED_H
#define GV2D_FIXED_H

#include "gv2d_config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct gv2d_vec2 {
    gv2d_fx x;
    gv2d_fx y;
} gv2d_vec2;

GV2D_API gv2d_fx gv2d_fx_from_int(long n);
GV2D_API long gv2d_fx_to_int(gv2d_fx x);
GV2D_API long gv2d_fx_floor_to_int(gv2d_fx x);
GV2D_API gv2d_fx gv2d_fx_abs(gv2d_fx x);
GV2D_API gv2d_fx gv2d_fx_min(gv2d_fx a, gv2d_fx b);
GV2D_API gv2d_fx gv2d_fx_max(gv2d_fx a, gv2d_fx b);
GV2D_API gv2d_fx gv2d_fx_clamp(gv2d_fx x, gv2d_fx lo, gv2d_fx hi);
GV2D_API gv2d_fx gv2d_fx_mul(gv2d_fx a, gv2d_fx b);
GV2D_API gv2d_fx gv2d_fx_div(gv2d_fx a, gv2d_fx b);

GV2D_API gv2d_wide gv2d_wide_abs(gv2d_wide x);
GV2D_API gv2d_wide gv2d_wide_mul_fx(gv2d_wide a, gv2d_fx b);

GV2D_API gv2d_vec2 gv2d_vec2_make(gv2d_fx x, gv2d_fx y);
GV2D_API gv2d_vec2 gv2d_vec2_sub(gv2d_vec2 a, gv2d_vec2 b);
GV2D_API gv2d_vec2 gv2d_vec2_add(gv2d_vec2 a, gv2d_vec2 b);
GV2D_API gv2d_vec2 gv2d_vec2_scale(gv2d_vec2 v, gv2d_fx s);
GV2D_API gv2d_wide gv2d_vec2_dot_wide(gv2d_vec2 a, gv2d_vec2 b);
GV2D_API gv2d_wide gv2d_vec2_cross_wide(gv2d_vec2 a, gv2d_vec2 b);
GV2D_API gv2d_wide gv2d_vec2_len2_wide(gv2d_vec2 v);

#ifdef __cplusplus
}
#endif

#endif
