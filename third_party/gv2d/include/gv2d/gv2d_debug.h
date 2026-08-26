#ifndef GV2D_DEBUG_H
#define GV2D_DEBUG_H

#include "gv2d_sensor.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GV2D_DEBUG_PRIM_NONE   0u
#define GV2D_DEBUG_PRIM_LINE   1u
#define GV2D_DEBUG_PRIM_CIRCLE 2u
#define GV2D_DEBUG_PRIM_CONE   3u
#define GV2D_DEBUG_PRIM_POINT  4u

typedef struct gv2d_debug_prim {
    unsigned int type;
    unsigned long tag;
    int id;
    gv2d_vec2 a;
    gv2d_vec2 b;
    gv2d_fx radius;
    gv2d_fx param;
} gv2d_debug_prim;

typedef struct gv2d_debug_stream {
    gv2d_debug_prim *items;
    int capacity;
    int count;
    int overflow;
} gv2d_debug_stream;

GV2D_API void gv2d_debug_stream_init(gv2d_debug_stream *stream, gv2d_debug_prim *items, int capacity);
GV2D_API int gv2d_debug_push(gv2d_debug_stream *stream, const gv2d_debug_prim *prim);
GV2D_API void gv2d_debug_sensor(gv2d_debug_stream *stream, const gv2d_sensor *sensor, unsigned long tag);
GV2D_API void gv2d_debug_hit_ray(gv2d_debug_stream *stream, const gv2d_sensor *sensor, const gv2d_hit *hit, unsigned long tag);

#ifdef __cplusplus
}
#endif

#endif
