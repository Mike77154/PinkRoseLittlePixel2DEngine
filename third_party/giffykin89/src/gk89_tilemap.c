#include "gk89_tilemap.h"

static int gk89_tilemap_capacity(const gk89_tilemap *tm)
{
    long total;
    if (tm == 0 || tm->width <= 0 || tm->height <= 0) {
        return 0;
    }
    total = (long)tm->width * (long)tm->height;
    if (total > (long)GK89_MAX_TILEMAP_CELLS) {
        total = (long)GK89_MAX_TILEMAP_CELLS;
    }
    return (int)total;
}

void gk89_tilemap_init(gk89_tilemap *tm, int width, int height, gk89_fix tile_w, gk89_fix tile_h)
{
    int i;
    if (tm == 0) {
        return;
    }
    tm->width = width;
    tm->height = height;
    tm->tile_w = tile_w;
    tm->tile_h = tile_h;
    tm->off_x = 0;
    tm->off_y = 0;
    for (i = 0; i < GK89_MAX_TILEMAP_CELLS; ++i) {
        tm->cells[i] = 0u;
    }
}

void gk89_tilemap_set_offset(gk89_tilemap *tm, gk89_fix x, gk89_fix y)
{
    if (tm == 0) {
        return;
    }
    tm->off_x = x;
    tm->off_y = y;
}

void gk89_tilemap_clear(gk89_tilemap *tm)
{
    int i;
    if (tm == 0) {
        return;
    }
    for (i = 0; i < GK89_MAX_TILEMAP_CELLS; ++i) {
        tm->cells[i] = 0u;
    }
}

int gk89_tilemap_index(const gk89_tilemap *tm, int col, int row)
{
    long idx;
    long total;
    if (tm == 0 || col < 0 || row < 0 || col >= tm->width || row >= tm->height) {
        return -1;
    }
    idx = (long)row * (long)tm->width + (long)col;
    total = (long)tm->width * (long)tm->height;
    if (idx < 0 || idx >= total || idx >= (long)GK89_MAX_TILEMAP_CELLS) {
        return -1;
    }
    return (int)idx;
}

void gk89_tilemap_set(gk89_tilemap *tm, int col, int row, unsigned int flags)
{
    int idx;
    idx = gk89_tilemap_index(tm, col, row);
    if (idx >= 0) {
        tm->cells[idx] = flags;
    }
}

unsigned int gk89_tilemap_get(const gk89_tilemap *tm, int col, int row)
{
    int idx;
    idx = gk89_tilemap_index(tm, col, row);
    if (idx < 0) {
        return 0u;
    }
    return tm->cells[idx];
}

int gk89_tilemap_world_to_col(const gk89_tilemap *tm, gk89_fix x)
{
    gk89_fix local;
    if (tm == 0 || tm->tile_w == 0) {
        return -1;
    }
    local = x - tm->off_x;
    if (local < 0) {
        return -1;
    }
    return (int)(local / tm->tile_w);
}

int gk89_tilemap_world_to_row(const gk89_tilemap *tm, gk89_fix y)
{
    gk89_fix local;
    if (tm == 0 || tm->tile_h == 0) {
        return -1;
    }
    local = y - tm->off_y;
    if (local < 0) {
        return -1;
    }
    return (int)(local / tm->tile_h);
}

gk89_rect gk89_tilemap_cell_rect(const gk89_tilemap *tm, int col, int row)
{
    gk89_rect r;
    r.x = 0;
    r.y = 0;
    r.w = 0;
    r.h = 0;
    if (tm != 0) {
        r.x = tm->off_x + (gk89_fix)col * tm->tile_w;
        r.y = tm->off_y + (gk89_fix)row * tm->tile_h;
        r.w = tm->tile_w;
        r.h = tm->tile_h;
    }
    return r;
}

int gk89_tilemap_point(gk89_tilemap *tm, gk89_fix x, gk89_fix y, unsigned int mask)
{
    int col;
    int row;
    unsigned int flags;
    col = gk89_tilemap_world_to_col(tm, x);
    row = gk89_tilemap_world_to_row(tm, y);
    flags = gk89_tilemap_get(tm, col, row);
    return (flags & mask) != 0u;
}

int gk89_tilemap_rect(gk89_tilemap *tm, gk89_rect rect, unsigned int mask)
{
    int c1;
    int r1;
    int c2;
    int r2;
    int c;
    int r;
    if (tm == 0 || mask == 0u) {
        return 0;
    }
    c1 = gk89_tilemap_world_to_col(tm, rect.x);
    r1 = gk89_tilemap_world_to_row(tm, rect.y);
    c2 = gk89_tilemap_world_to_col(tm, rect.x + rect.w - 1);
    r2 = gk89_tilemap_world_to_row(tm, rect.y + rect.h - 1);
    if (c1 < 0) { c1 = 0; }
    if (r1 < 0) { r1 = 0; }
    if (c2 >= tm->width) { c2 = tm->width - 1; }
    if (r2 >= tm->height) { r2 = tm->height - 1; }
    if (c2 < c1 || r2 < r1) {
        return 0;
    }
    for (r = r1; r <= r2; ++r) {
        for (c = c1; c <= c2; ++c) {
            if ((gk89_tilemap_get(tm, c, r) & mask) != 0u) {
                return 1;
            }
        }
    }
    return 0;
}

int gk89_tilemap_line(gk89_tilemap *tm, gk89_fix x1, gk89_fix y1, gk89_fix x2, gk89_fix y2, unsigned int mask)
{
    gk89_fix dx;
    gk89_fix dy;
    gk89_fix ax;
    gk89_fix ay;
    gk89_fix x;
    gk89_fix y;
    int steps;
    int i;
    if (tm == 0) {
        return 0;
    }
    dx = x2 - x1;
    dy = y2 - y1;
    ax = GK89_ABS(dx);
    ay = GK89_ABS(dy);
    steps = GK89_TO_INT(GK89_MAX(ax, ay));
    if (steps < 1) {
        steps = 1;
    }
    if (steps > GK89_MAX_SCAN_STEPS) {
        steps = GK89_MAX_SCAN_STEPS;
    }
    for (i = 0; i <= steps; ++i) {
        x = x1 + (dx * (gk89_fix)i) / (gk89_fix)steps;
        y = y1 + (dy * (gk89_fix)i) / (gk89_fix)steps;
        if (gk89_tilemap_point(tm, x, y, mask)) {
            return 1;
        }
    }
    return 0;
}

int gk89_tilemap_bake_to_world(gk89_tilemap *tm, gk89_world *w, int object_type, unsigned int tile_mask, unsigned int object_flags, int max_to_add)
{
    int c;
    int r;
    int added;
    int cap;
    int id;
    gk89_rect tr;
    if (tm == 0 || w == 0 || tile_mask == 0u) {
        return 0;
    }
    added = 0;
    cap = gk89_tilemap_capacity(tm);
    (void)cap;
    for (r = 0; r < tm->height; ++r) {
        for (c = 0; c < tm->width; ++c) {
            if ((gk89_tilemap_get(tm, c, r) & tile_mask) != 0u) {
                if (max_to_add >= 0 && added >= max_to_add) {
                    return added;
                }
                tr = gk89_tilemap_cell_rect(tm, c, r);
                id = gk89_world_add(w, object_type, tr.x, tr.y, tr.w, tr.h, object_flags);
                if (id != GK89_ID_NONE) {
                    added++;
                }
            }
        }
    }
    return added;
}
