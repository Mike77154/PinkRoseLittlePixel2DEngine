#ifndef GV2D_CONE_H
#define GV2D_CONE_H

#include "gv2d_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* tan(total_fov / 2), encoded with GV2D_FX_SHIFT fractional bits. */
#define GV2D_TAN_FOV_20   ((gv2d_fx)45L)
#define GV2D_TAN_FOV_30   ((gv2d_fx)69L)
#define GV2D_TAN_FOV_45   ((gv2d_fx)106L)
#define GV2D_TAN_FOV_60   ((gv2d_fx)148L)
#define GV2D_TAN_FOV_75   ((gv2d_fx)196L)
#define GV2D_TAN_FOV_90   ((gv2d_fx)256L)
#define GV2D_TAN_FOV_120  ((gv2d_fx)443L)
#define GV2D_TAN_FOV_150  ((gv2d_fx)956L)
#define GV2D_TAN_FOV_160  ((gv2d_fx)1452L)

GV2D_API gv2d_wide gv2d_distance_sq(gv2d_vec2 a, gv2d_vec2 b);
GV2D_API int gv2d_in_range(gv2d_vec2 origin, gv2d_vec2 point, gv2d_fx range, gv2d_fx extra_radius);
GV2D_API int gv2d_in_cone(
    gv2d_vec2 origin,
    gv2d_vec2 forward,
    gv2d_vec2 point,
    gv2d_fx tan_half_fov,
    gv2d_wide *out_dot,
    gv2d_wide *out_cross_abs
);

#ifdef __cplusplus
}
#endif

#endif
