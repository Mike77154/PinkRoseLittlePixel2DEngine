#ifndef GV2D_SENSOR_H
#define GV2D_SENSOR_H

#include "gv2d_cone.h"

#ifdef __cplusplus
extern "C" {
#endif

GV2D_API void gv2d_sensor_defaults(gv2d_sensor *sensor);
GV2D_API void gv2d_query_clear(gv2d_query *query);
GV2D_API int gv2d_sensor_query(
    const gv2d_sensor *sensor,
    const gv2d_target *targets,
    int target_count,
    const gv2d_world *world,
    gv2d_hit *out_hits,
    int max_hits,
    gv2d_query *out_query
);

#ifdef __cplusplus
}
#endif

#endif
