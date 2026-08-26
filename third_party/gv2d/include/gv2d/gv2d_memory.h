#ifndef GV2D_MEMORY_H
#define GV2D_MEMORY_H

#include "gv2d_sensor.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct gv2d_memory_config {
    gv2d_fx max_suspicion;
    gv2d_fx seen_gain;
    gv2d_fx suspected_gain;
    gv2d_fx decay;
    unsigned int forget_ticks;
} gv2d_memory_config;

typedef struct gv2d_memory {
    int has_contact;
    int target_id;
    gv2d_vec2 last_seen;
    unsigned int ticks_since_seen;
    gv2d_fx suspicion;
} gv2d_memory;

GV2D_API void gv2d_memory_config_defaults(gv2d_memory_config *config);
GV2D_API void gv2d_memory_clear(gv2d_memory *memory);
GV2D_API void gv2d_memory_update_from_query(
    gv2d_memory *memory,
    const gv2d_memory_config *config,
    const gv2d_hit *hits,
    const gv2d_query *query
);

#ifdef __cplusplus
}
#endif

#endif
