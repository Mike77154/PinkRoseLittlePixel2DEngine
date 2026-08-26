#include "gv2d/gv2d_los.h"

static int gv2d_abs_int(int x)
{
    return x < 0 ? -x : x;
}

static int gv2d_sign_int(int x)
{
    if (x < 0) {
        return -1;
    }
    if (x > 0) {
        return 1;
    }
    return 0;
}

static int gv2d_world_to_tile(gv2d_fx v, gv2d_fx tile_size)
{
    gv2d_fx s;

    s = tile_size;
    if (s <= 0) {
        s = GV2D_FX_ONE;
    }
    return (int)(v / s);
}

int gv2d_grid_cell_blocked(const gv2d_grid *grid, int x, int y)
{
    unsigned char cell;

    if (grid == 0 || grid->cells == 0 || grid->width <= 0 || grid->height <= 0) {
        return GV2D_TRUE;
    }

    if (x < 0 || y < 0 || x >= grid->width || y >= grid->height) {
        return grid->out_of_bounds_blocked ? GV2D_TRUE : GV2D_FALSE;
    }

    cell = grid->cells[(y * grid->width) + x];
    if (grid->solid_mask == 0u) {
        return cell != 0u ? GV2D_TRUE : GV2D_FALSE;
    }

    return (cell & grid->solid_mask) != 0u ? GV2D_TRUE : GV2D_FALSE;
}

int gv2d_grid_raycast_blocked(
    void *user,
    gv2d_vec2 from,
    gv2d_vec2 to,
    int owner_id,
    int target_id
)
{
    const gv2d_grid *grid;
    int x0;
    int y0;
    int x1;
    int y1;
    int x;
    int y;
    int dx;
    int dy;
    int sx;
    int sy;
    int err;
    int done;
    int first;

    (void)owner_id;
    (void)target_id;

    grid = (const gv2d_grid *)user;
    if (grid == 0) {
        return GV2D_FALSE;
    }

    x0 = gv2d_world_to_tile(from.x, grid->tile_size);
    y0 = gv2d_world_to_tile(from.y, grid->tile_size);
    x1 = gv2d_world_to_tile(to.x, grid->tile_size);
    y1 = gv2d_world_to_tile(to.y, grid->tile_size);

    x = x0;
    y = y0;
    dx = gv2d_abs_int(x1 - x0);
    dy = gv2d_abs_int(y1 - y0);
    sx = gv2d_sign_int(x1 - x0);
    sy = gv2d_sign_int(y1 - y0);
    err = dx - dy;
    done = GV2D_FALSE;
    first = GV2D_TRUE;

    while (!done) {
        int is_end;
        int check_cell;
        int e2;

        is_end = (x == x1 && y == y1) ? GV2D_TRUE : GV2D_FALSE;
        check_cell = GV2D_TRUE;
        if (first && grid->ignore_start_tile) {
            check_cell = GV2D_FALSE;
        }
        if (is_end && grid->ignore_end_tile) {
            check_cell = GV2D_FALSE;
        }

        if (check_cell && gv2d_grid_cell_blocked(grid, x, y)) {
            return GV2D_TRUE;
        }

        if (is_end) {
            done = GV2D_TRUE;
        } else {
            e2 = err * 2;
            if (e2 > -dy) {
                err -= dy;
                x += sx;
            }
            if (e2 < dx) {
                err += dx;
                y += sy;
            }
        }
        first = GV2D_FALSE;
    }

    return GV2D_FALSE;
}
