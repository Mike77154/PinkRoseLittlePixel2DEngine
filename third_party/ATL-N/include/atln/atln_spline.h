#ifndef ATLN_SPLINE_H
#define ATLN_SPLINE_H

#include "atln_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_SplinePoint {
    ATLN_Fixed value;
} ATLN_SplinePoint;

typedef enum ATLN_SplineKind {
    ATLN_SPLINE_LINEAR = 0,
    ATLN_SPLINE_BEZIER,
    ATLN_SPLINE_CATMULL
} ATLN_SplineKind;

ATLN_Fixed atln_spline_lerp(ATLN_Fixed a, ATLN_Fixed b, ATLN_Fixed t);
ATLN_Fixed atln_spline_eval(ATLN_SplineKind kind, const ATLN_SplinePoint *points, int count, ATLN_Fixed t);
ATLN_Fixed atln_spline_eval_loop(ATLN_SplineKind kind, const ATLN_SplinePoint *points, int count, ATLN_Fixed t, int circles);

#ifdef __cplusplus
}
#endif

#endif
