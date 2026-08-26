#ifndef GK89_TILEMAP_H
#define GK89_TILEMAP_H

#include "gk89_core.h"

/*
    Static tilemap helper for engines that want GM-like tile collision IDs
    or Construct-like tile movement blockers without allocating memory.
    A cell value of 0 is empty. Any non-zero value is occupied; bits can be
    interpreted by the host engine as solid/jump-thru/trigger/etc.
*/

#define GK89_TILE_EMPTY 0u
#define GK89_TILE_SOLID 0x0001u
#define GK89_TILE_JUMPTHRU 0x0002u
#define GK89_TILE_TRIGGER 0x0004u
#define GK89_TILE_SLOPE 0x0008u

typedef struct gk89_tilemap {
    int width;
    int height;
    gk89_fix tile_w;
    gk89_fix tile_h;
    gk89_fix off_x;
    gk89_fix off_y;
    unsigned int cells[GK89_MAX_TILEMAP_CELLS];
} gk89_tilemap;

#ifdef __cplusplus
extern "C" {
#endif

void gk89_tilemap_init(gk89_tilemap *tm, int width, int height, gk89_fix tile_w, gk89_fix tile_h);
void gk89_tilemap_set_offset(gk89_tilemap *tm, gk89_fix x, gk89_fix y);
void gk89_tilemap_clear(gk89_tilemap *tm);
int gk89_tilemap_index(const gk89_tilemap *tm, int col, int row);
void gk89_tilemap_set(gk89_tilemap *tm, int col, int row, unsigned int flags);
unsigned int gk89_tilemap_get(const gk89_tilemap *tm, int col, int row);
int gk89_tilemap_world_to_col(const gk89_tilemap *tm, gk89_fix x);
int gk89_tilemap_world_to_row(const gk89_tilemap *tm, gk89_fix y);
gk89_rect gk89_tilemap_cell_rect(const gk89_tilemap *tm, int col, int row);
int gk89_tilemap_point(gk89_tilemap *tm, gk89_fix x, gk89_fix y, unsigned int mask);
int gk89_tilemap_rect(gk89_tilemap *tm, gk89_rect rect, unsigned int mask);
int gk89_tilemap_line(gk89_tilemap *tm, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, unsigned int mask);
int gk89_tilemap_bake_to_world(gk89_tilemap *tm, gk89_world *w, int object_type, unsigned int tile_mask, unsigned int object_flags, int max_to_add);

#ifdef __cplusplus
}
#endif

#endif
