#ifndef GV2D_LOS_H
#define GV2D_LOS_H

#include "gv2d_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct gv2d_grid {
    const unsigned char *cells;
    int width;
    int height;
    unsigned char solid_mask;
    gv2d_fx tile_size;
    int out_of_bounds_blocked;
    int ignore_start_tile;
    int ignore_end_tile;
} gv2d_grid;

GV2D_API int gv2d_grid_cell_blocked(const gv2d_grid *grid, int x, int y);
GV2D_API int gv2d_grid_raycast_blocked(
    void *user,
    gv2d_vec2 from,
    gv2d_vec2 to,
    int owner_id,
    int target_id
);

#ifdef __cplusplus
}
#endif

#endif
