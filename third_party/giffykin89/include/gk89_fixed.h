#ifndef GK89_FIXED_H
#define GK89_FIXED_H

#include "gk89_config.h"

/*
    Fixed point type.
    gk89_i32 is intentionally a C89 long. On the usual 32-bit/64-bit targets,
    long is at least 32 bits. Keep world coordinates sane to avoid overflow.
*/
typedef long gk89_i32;
typedef unsigned long gk89_u32;
typedef gk89_i32 gk89_fix;

#define GK89_TRUE 1
#define GK89_FALSE 0

#define GK89_ONE ((gk89_fix)1L << GK89_FIX_SHIFT)
#define GK89_HALF (GK89_ONE / 2L)
#define GK89_FROM_INT(n) ((gk89_fix)(n) * GK89_ONE)
#define GK89_TO_INT(x) ((int)((x) / GK89_ONE))
#define GK89_ABS(x) (((x) < 0) ? -(x) : (x))
#define GK89_MIN(a,b) (((a) < (b)) ? (a) : (b))
#define GK89_MAX(a,b) (((a) > (b)) ? (a) : (b))
#define GK89_CLAMP(v,lo,hi) (((v) < (lo)) ? (lo) : (((v) > (hi)) ? (hi) : (v)))

#ifdef __cplusplus
extern "C" {
#endif

gk89_fix gk89_fix_mul(gk89_fix a, gk89_fix b);
gk89_fix gk89_fix_div(gk89_fix a, gk89_fix b);
gk89_fix gk89_fix_lerp(gk89_fix a, gk89_fix b, gk89_fix t);

#ifdef __cplusplus
}
#endif

#endif
