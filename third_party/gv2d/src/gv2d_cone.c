#include "gv2d/gv2d_cone.h"

gv2d_wide gv2d_distance_sq(gv2d_vec2 a, gv2d_vec2 b)
{
    gv2d_vec2 d;

    d = gv2d_vec2_sub(b, a);
    return gv2d_vec2_len2_wide(d);
}

int gv2d_in_range(gv2d_vec2 origin, gv2d_vec2 point, gv2d_fx range, gv2d_fx extra_radius)
{
    gv2d_fx r;
    gv2d_wide d2;
    gv2d_wide r2;

    if (range < 0) {
        return GV2D_FALSE;
    }

    r = (gv2d_fx)(range + gv2d_fx_max(extra_radius, 0));
    d2 = gv2d_distance_sq(origin, point);
    r2 = (gv2d_wide)r * (gv2d_wide)r;

    return d2 <= r2 ? GV2D_TRUE : GV2D_FALSE;
}

int gv2d_in_cone(
    gv2d_vec2 origin,
    gv2d_vec2 forward,
    gv2d_vec2 point,
    gv2d_fx tan_half_fov,
    gv2d_wide *out_dot,
    gv2d_wide *out_cross_abs
)
{
    gv2d_vec2 rel;
    gv2d_wide dot;
    gv2d_wide cross;
    gv2d_wide cross_abs;
    gv2d_wide limit;

    if (tan_half_fov < 0) {
        if (out_dot != 0) {
            *out_dot = 0;
        }
        if (out_cross_abs != 0) {
            *out_cross_abs = 0;
        }
        return GV2D_FALSE;
    }

    rel = gv2d_vec2_sub(point, origin);
    dot = gv2d_vec2_dot_wide(forward, rel);
    cross = gv2d_vec2_cross_wide(forward, rel);
    cross_abs = gv2d_wide_abs(cross);

    if (out_dot != 0) {
        *out_dot = dot;
    }
    if (out_cross_abs != 0) {
        *out_cross_abs = cross_abs;
    }

    if (dot <= 0) {
        return GV2D_FALSE;
    }

    limit = gv2d_wide_mul_fx(dot, tan_half_fov);
    return cross_abs <= limit ? GV2D_TRUE : GV2D_FALSE;
}
