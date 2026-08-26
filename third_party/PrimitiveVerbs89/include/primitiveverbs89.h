#ifndef PRIMITIVEVERBS89_H
#define PRIMITIVEVERBS89_H
#include "primitive2d_database89.h"
#ifdef __cplusplus
extern "C" {
#endif
#define PV89_VERSION_MAJOR 0
#define PV89_VERSION_MINOR 1
#define PV89_VERSION_PATCH 0
#define PV89_INVALID_SHAPE P2D89_SHAPE_COUNT
P2D89_ShapeId pv89_resolve(const char *figure_name);
const char *pv89_canonical_name(const char *figure_name);
int pv89_is_figure(const char *figure_name);
#ifdef __cplusplus
}
#endif
#endif
