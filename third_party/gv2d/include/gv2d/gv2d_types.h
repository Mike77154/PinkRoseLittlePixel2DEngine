#ifndef GV2D_TYPES_H
#define GV2D_TYPES_H

#include "gv2d_fixed.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GV2D_TARGET_DISABLED 0x0001u

#define GV2D_SENSOR_REQUIRE_LOS          0x0001u
#define GV2D_SENSOR_USE_NEAR_360         0x0002u
#define GV2D_SENSOR_USE_PERIPHERAL_CONE  0x0004u
#define GV2D_SENSOR_LOS_FOR_NEAR_360     0x0008u
#define GV2D_SENSOR_LOS_FOR_PERIPHERAL   0x0010u
#define GV2D_SENSOR_SKIP_DISABLED        0x0020u

#define GV2D_HIT_KIND_NONE       0u
#define GV2D_HIT_KIND_NEAR_360   1u
#define GV2D_HIT_KIND_CORE_CONE  2u
#define GV2D_HIT_KIND_PERIPHERAL 3u

typedef struct gv2d_target {
    int id;
    unsigned long mask;
    gv2d_vec2 center;
    gv2d_fx radius;
    unsigned int flags;
} gv2d_target;

typedef struct gv2d_sensor {
    int owner_id;
    unsigned long detect_mask;
    unsigned int flags;

    gv2d_vec2 origin;
    gv2d_vec2 forward;

    gv2d_fx range;
    gv2d_fx near_range;
    gv2d_fx peripheral_range;

    gv2d_fx fov_tan;
    gv2d_fx peripheral_tan;
} gv2d_sensor;

struct gv2d_world;

typedef int (*gv2d_raycast_blocked_fn)(
    void *user,
    gv2d_vec2 from,
    gv2d_vec2 to,
    int owner_id,
    int target_id
);

typedef int (*gv2d_target_filter_fn)(
    void *user,
    const gv2d_sensor *sensor,
    const gv2d_target *target
);

typedef struct gv2d_world {
    void *user;
    gv2d_raycast_blocked_fn raycast_blocked;
    gv2d_target_filter_fn target_filter;
} gv2d_world;

typedef struct gv2d_hit {
    int target_index;
    int target_id;
    unsigned int kind;
    int blocked;

    gv2d_vec2 target_center;
    gv2d_wide dist2;
    gv2d_wide dot;
    gv2d_wide cross_abs;
    gv2d_fx score;
} gv2d_hit;

typedef struct gv2d_query {
    int candidates;
    int tested;
    int detected;
    int written;
    int overflow;

    int best_hit_index;
    int best_target_index;
    int best_target_id;
    gv2d_fx best_score;
    gv2d_wide best_dist2;
} gv2d_query;

#ifdef __cplusplus
}
#endif

#endif
