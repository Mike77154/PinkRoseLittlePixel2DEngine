#ifndef PRIMITIVE2D_BRIDGE89_H
#define PRIMITIVE2D_BRIDGE89_H

#include "primitive2d_database89.h"

#ifdef __cplusplus
extern "C" {
#endif

#define P2DB89_VERSION_MAJOR 0
#define P2DB89_VERSION_MINOR 1
#define P2DB89_VERSION_PATCH 0

#define P2DB89_PROVIDER_ERROR   (-1)
#define P2DB89_PROVIDER_DECLINE 0
#define P2DB89_PROVIDER_HANDLED 1

#ifndef P2DB89_MAX_POINTS
#define P2DB89_MAX_POINTS 4096
#endif
#ifndef P2DB89_MAX_SUBPATHS
#define P2DB89_MAX_SUBPATHS 128
#endif
#ifndef P2DB89_MAX_INTERSECTIONS
#define P2DB89_MAX_INTERSECTIONS 2048
#endif
#ifndef P2DB89_CURVE_STEPS
#define P2DB89_CURVE_STEPS 12
#endif

typedef signed int p2db89_i32;
typedef unsigned int p2db89_u32;
typedef unsigned short p2db89_u16;

typedef struct P2DB89_Point_s { p2db89_i32 x; p2db89_i32 y; } P2DB89_Point;

typedef struct P2DB89_Transform_s {
    p2db89_i32 x;
    p2db89_i32 y;
    p2db89_i32 width;
    p2db89_i32 height;
    p2db89_u16 rotation_turn;
} P2DB89_Transform;

typedef struct P2DB89_Style_s {
    unsigned long color;
    p2db89_i32 stroke_width;
    unsigned char fill;
    unsigned char stroke;
} P2DB89_Style;

typedef int (*p2db89_draw_point_fn)(void *user, p2db89_i32 x, p2db89_i32 y,
                                     unsigned long color, p2db89_i32 size);
typedef int (*p2db89_draw_line_fn)(void *user, p2db89_i32 x1, p2db89_i32 y1,
                                    p2db89_i32 x2, p2db89_i32 y2,
                                    unsigned long color, p2db89_i32 width);
typedef int (*p2db89_fill_span_fn)(void *user, p2db89_i32 y,
                                    p2db89_i32 x1, p2db89_i32 x2,
                                    unsigned long color);

typedef struct P2DB89_DrawProvider_s {
    p2db89_draw_point_fn draw_point;
    p2db89_draw_line_fn draw_line;
    p2db89_fill_span_fn fill_span;
    void *user;
} P2DB89_DrawProvider;

typedef struct P2DB89_Subpath_s {
    unsigned short first;
    unsigned short count;
    unsigned char closed;
} P2DB89_Subpath;

typedef struct Primitive2DBridge89_s {
    P2DB89_DrawProvider provider;
    P2DB89_Point points[P2DB89_MAX_POINTS];
    P2DB89_Subpath subpaths[P2DB89_MAX_SUBPATHS];
    p2db89_i32 intersections[P2DB89_MAX_INTERSECTIONS];
    unsigned short point_count;
    unsigned short subpath_count;
    int last_error;
} Primitive2DBridge89;

void p2db89_init(Primitive2DBridge89 *ctx);
void p2db89_set_provider(Primitive2DBridge89 *ctx, const P2DB89_DrawProvider *provider);
void p2db89_transform_defaults(P2DB89_Transform *t);
void p2db89_style_defaults(P2DB89_Style *s);
int p2db89_draw_id(Primitive2DBridge89 *ctx, P2D89_ShapeId id,
                   const P2DB89_Transform *transform, const P2DB89_Style *style);
int p2db89_draw_name(Primitive2DBridge89 *ctx, const char *name,
                     const P2DB89_Transform *transform, const P2DB89_Style *style);

#ifdef __cplusplus
}
#endif
#endif
