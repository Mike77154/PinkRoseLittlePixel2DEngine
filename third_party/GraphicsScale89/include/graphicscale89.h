#ifndef GRAPHICSCALE89_H
#define GRAPHICSCALE89_H

#include <limits.h>

#if UINT_MAX != 0xFFFFFFFFU
#error GraphicsScale89 requires 32-bit unsigned int
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define GS89_VERSION_MAJOR 0
#define GS89_VERSION_MINOR 1
#define GS89_VERSION_PATCH 0

#define GS89_MODE_IDENTITY 0
#define GS89_MODE_FACTOR   1
#define GS89_MODE_PERCENT  2
#define GS89_MODE_TARGET   3

#define GS89_Q16_ONE 65536
#define GS89_MAX_DIM 32767
#define GS89_MAX_FACTOR_Q16 (16 * GS89_Q16_ONE)

typedef signed int gs89_s32;
typedef unsigned int gs89_u32;

typedef struct GS89_Spec_s {
    int mode;
    gs89_s32 scale_x_q16;
    gs89_s32 scale_y_q16;
    gs89_s32 percent_x;
    gs89_s32 percent_y;
    gs89_s32 target_w;
    gs89_s32 target_h;
} GS89_Spec;

void gs89_identity(GS89_Spec *spec);
int gs89_set_factor_q16(GS89_Spec *spec, gs89_s32 x_q16, gs89_s32 y_q16);
int gs89_set_factor_ratio(GS89_Spec *spec, gs89_s32 x_num, gs89_s32 x_den,
                          gs89_s32 y_num, gs89_s32 y_den);
int gs89_set_percent(GS89_Spec *spec, gs89_s32 percent_x, gs89_s32 percent_y);
int gs89_set_target(GS89_Spec *spec, gs89_s32 width, gs89_s32 height);

int gs89_resolve_size(const GS89_Spec *spec, gs89_s32 source_w, gs89_s32 source_h,
                      gs89_s32 *out_w, gs89_s32 *out_h);
gs89_s32 gs89_scale_x(const GS89_Spec *spec, gs89_s32 source_w, gs89_s32 source_h,
                       gs89_s32 value);
gs89_s32 gs89_scale_y(const GS89_Spec *spec, gs89_s32 source_w, gs89_s32 source_h,
                       gs89_s32 value);

#ifdef __cplusplus
}
#endif

#endif
