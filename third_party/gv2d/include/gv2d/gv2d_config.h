#ifndef GV2D_CONFIG_H
#define GV2D_CONFIG_H

/*
   Giffy Vision 2D - configuration
   C89-style headers, caller-owned memory, integer fixed-point math.
*/

#ifdef __cplusplus
extern "C" {
#endif

#ifndef GV2D_API
#define GV2D_API extern
#endif

#ifndef GV2D_FX_SHIFT
#define GV2D_FX_SHIFT 8
#endif

typedef long gv2d_fx;

#if defined(_MSC_VER)
typedef __int64 gv2d_wide;
#else
typedef long long gv2d_wide;
#endif

#define GV2D_TRUE 1
#define GV2D_FALSE 0

#define GV2D_FX_ONE ((gv2d_fx)1L << GV2D_FX_SHIFT)
#define GV2D_ID_NONE (-1)

#ifdef __cplusplus
}
#endif

#endif
