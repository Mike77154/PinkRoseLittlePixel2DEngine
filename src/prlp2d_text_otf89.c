#include "prlp2d_text_otf89.h"
#include "glyphwifettf.h"
#include <string.h>

static int prlp2dotf89_scale_units(int v, int px, unsigned short upem)
{
    if (upem == 0U) return 0;
    return (v * px) / (int)upem;
}

static int prlp2dotf89_fixed_to_px(otf_fixed v, int px, unsigned short upem)
{
    long units;
    units = v / OTF_FIXED_ONE;
    if (units > 32767L) units = 32767L;
    if (units < -32768L) units = -32768L;
    return prlp2dotf89_scale_units((int)units, px, upem);
}

static int prlp2dotf89_abs(int v) { return v < 0 ? -v : v; }

static int prlp2dotf89_add_edge(PRLP2DOTFRaster89 *r, int x0, int y0, int x1, int y1)
{
    PRLP2DOTF89_Edge *e;
    if (!r) return 0;
    if (x0 == x1 && y0 == y1) return 1;
    if (r->edge_count >= PRLP2DOTF89_MAX_EDGES) return 0;
    if (x0 < -32768 || x0 > 32767 || y0 < -32768 || y0 > 32767 ||
        x1 < -32768 || x1 > 32767 || y1 < -32768 || y1 > 32767) return 0;
    e = &r->edges[r->edge_count++];
    e->x0 = (short)x0; e->y0 = (short)y0;
    e->x1 = (short)x1; e->y1 = (short)y1;
    return 1;
}

static int prlp2dotf89_lerp(int a, int b, int t256)
{
    return a + ((b - a) * t256) / 256;
}

static int prlp2dotf89_flatten_cubic(PRLP2DOTFRaster89 *r,
                                  int x0, int y0,
                                  int x1, int y1,
                                  int x2, int y2,
                                  int x3, int y3)
{
    int steps;
    int span;
    int i;
    int px;
    int py;
    span = prlp2dotf89_abs(x3 - x0) + prlp2dotf89_abs(y3 - y0) +
           prlp2dotf89_abs(x1 - x0) + prlp2dotf89_abs(y1 - y0) +
           prlp2dotf89_abs(x2 - x3) + prlp2dotf89_abs(y2 - y3);
    steps = 6 + span / 12;
    if (steps < 6) steps = 6;
    if (steps > 24) steps = 24;
    px = x0; py = y0;
    for (i = 1; i <= steps; ++i) {
        int t;
        int ax, ay, bx, by, cx, cy;
        int dx, dy, ex, ey;
        int nx, ny;
        t = (i * 256) / steps;
        ax = prlp2dotf89_lerp(x0, x1, t); ay = prlp2dotf89_lerp(y0, y1, t);
        bx = prlp2dotf89_lerp(x1, x2, t); by = prlp2dotf89_lerp(y1, y2, t);
        cx = prlp2dotf89_lerp(x2, x3, t); cy = prlp2dotf89_lerp(y2, y3, t);
        dx = prlp2dotf89_lerp(ax, bx, t); dy = prlp2dotf89_lerp(ay, by, t);
        ex = prlp2dotf89_lerp(bx, cx, t); ey = prlp2dotf89_lerp(by, cy, t);
        nx = prlp2dotf89_lerp(dx, ex, t); ny = prlp2dotf89_lerp(dy, ey, t);
        if (!prlp2dotf89_add_edge(r, px, py, nx, ny)) return 0;
        px = nx; py = ny;
    }
    return 1;
}

static void prlp2dotf89_sort(short *a, unsigned short n)
{
    unsigned short i;
    for (i = 1U; i < n; ++i) {
        short v;
        unsigned short j;
        v = a[i]; j = i;
        while (j > 0U && a[j - 1U] > v) { a[j] = a[j - 1U]; --j; }
        a[j] = v;
    }
}

static void prlp2dotf89_clear_rect(PRLP2DOTFRaster89 *r, int x, int y, int w, int h)
{
    int yy;
    if (!r || !r->pixels) return;
    for (yy = 0; yy < h; ++yy) {
        memset(r->pixels + (unsigned long)(y + yy) * r->stride + x, 0, (unsigned int)w);
    }
}

static int prlp2dotf89_raster_edges(PRLP2DOTFRaster89 *r, int atlas_x, int atlas_y, int w, int h,
                                int offset_x, int offset_y)
{
    int y;
    if (!r || !r->pixels) return 0;
    prlp2dotf89_clear_rect(r, atlas_x, atlas_y, w, h);
    for (y = 0; y < h; ++y) {
        unsigned short count;
        unsigned short i;
        int sy;
        sy = y + offset_y;
        count = 0U;
        for (i = 0U; i < r->edge_count; ++i) {
            const PRLP2DOTF89_Edge *e;
            int y0, y1;
            int x;
            e = &r->edges[i];
            y0 = e->y0; y1 = e->y1;
            if (y0 == y1) continue;
            if (!((sy >= y0 && sy < y1) || (sy >= y1 && sy < y0))) continue;
            if (count >= PRLP2DOTF89_MAX_XSECTS) break;
            x = e->x0 + ((sy - y0) * (e->x1 - e->x0)) / (y1 - y0);
            x -= offset_x;
            if (x < -32768) x = -32768;
            if (x > 32767) x = 32767;
            r->xsects[count++] = (short)x;
        }
        prlp2dotf89_sort(r->xsects, count);
        for (i = 0U; i + 1U < count; i = (unsigned short)(i + 2U)) {
            int x0, x1, x;
            x0 = r->xsects[i]; x1 = r->xsects[i + 1U];
            if (x1 < x0) { int t; t = x0; x0 = x1; x1 = t; }
            if (x0 < 0) x0 = 0;
            if (x1 >= w) x1 = w - 1;
            for (x = x0; x <= x1; ++x) {
                r->pixels[(unsigned long)(atlas_y + y) * r->stride + (atlas_x + x)] = 255U;
            }
        }
    }
    return 1;
}

void prlp2dotf89_init(PRLP2DOTFRaster89 *r, unsigned char *pixels,
                   unsigned short w, unsigned short h, unsigned short stride)
{
    if (!r) return;
    memset(r, 0, sizeof(*r));
    r->pixels = pixels; r->width = w; r->height = h; r->stride = stride;
    if (pixels) memset(pixels, 0, (unsigned long)stride * h);
}

void prlp2dotf89_reset(PRLP2DOTFRaster89 *r, int pixel_size)
{
    unsigned char *pixels;
    unsigned short w, h, stride;
    if (!r) return;
    pixels = r->pixels; w = r->width; h = r->height; stride = r->stride;
    memset(r, 0, sizeof(*r));
    r->pixels = pixels; r->width = w; r->height = h; r->stride = stride;
    r->pixel_size = pixel_size;
    if (pixels) memset(pixels, 0, (unsigned long)stride * h);
}

const PRLP2DOTF89_Glyph *prlp2dotf89_find(const PRLP2DOTFRaster89 *r, unsigned long codepoint)
{
    unsigned short i;
    if (!r) return (const PRLP2DOTF89_Glyph *)0;
    for (i = 0U; i < r->glyph_count; ++i) if (r->glyphs[i].used && r->glyphs[i].codepoint == codepoint) return &r->glyphs[i];
    return (const PRLP2DOTF89_Glyph *)0;
}

static int prlp2dotf89_pack(PRLP2DOTFRaster89 *r, int w, int h, int *out_x, int *out_y)
{
    if (!r || !out_x || !out_y || w < 0 || h < 0) return 0;
    if (w == 0 || h == 0) { *out_x = 0; *out_y = 0; return 1; }
    if (w + 2 > (int)r->width || h + 2 > (int)r->height) return 0;
    if ((int)r->pack_x + w + 1 > (int)r->width) {
        r->pack_x = 0U;
        r->pack_y = (unsigned short)(r->pack_y + r->row_h + 1U);
        r->row_h = 0U;
    }
    if ((int)r->pack_y + h + 1 > (int)r->height) return 0;
    *out_x = r->pack_x; *out_y = r->pack_y;
    r->pack_x = (unsigned short)(r->pack_x + w + 1);
    if (h > (int)r->row_h) r->row_h = (unsigned short)h;
    return 1;
}

int prlp2dotf89_ensure_glyph(PRLP2DOTFRaster89 *r, const otf_font *font,
                         unsigned long codepoint, const PRLP2DOTF89_Glyph **out_glyph)
{
    otf_glyph_path path;
    PRLP2DOTF89_Glyph *g;
    unsigned short gid;
    unsigned short i;
    int minx, maxx, miny, maxy;
    int cx, cy, sx, sy;
    int have;
    int ax, ay;
    int w, h;
    unsigned short upem;
    const PRLP2DOTF89_Glyph *found;
    if (!r || !font || r->pixel_size <= 0) return 0;
    found = prlp2dotf89_find(r, codepoint);
    if (found) { if (out_glyph) *out_glyph = found; return 1; }
    if (r->glyph_count >= PRLP2DOTF89_MAX_GLYPHS) return 0;
    gid = otf_glyph_index_for_codepoint(font, codepoint);
    memset(&path, 0, sizeof(path));
    if (otf_decode_glyph_path(font, gid, &path) != OTF_OK) return 0;
    upem = font->units_per_em ? font->units_per_em : 1000U;
    minx = 32767; maxx = -32768; miny = 32767; maxy = -32768; have = 0;
    for (i = 0U; i < path.count; ++i) {
        const otf_path_cmd *c;
        int xs[3], ys[3], n, k;
        c = &path.cmds[i]; n = 0;
        if (c->op == OTF_PATH_MOVE || c->op == OTF_PATH_LINE) {
            xs[0] = prlp2dotf89_fixed_to_px(c->x1, r->pixel_size, upem);
            ys[0] = prlp2dotf89_fixed_to_px(c->y1, r->pixel_size, upem); n = 1;
        } else if (c->op == OTF_PATH_CUBIC) {
            xs[0] = prlp2dotf89_fixed_to_px(c->x1, r->pixel_size, upem);
            ys[0] = prlp2dotf89_fixed_to_px(c->y1, r->pixel_size, upem);
            xs[1] = prlp2dotf89_fixed_to_px(c->x2, r->pixel_size, upem);
            ys[1] = prlp2dotf89_fixed_to_px(c->y2, r->pixel_size, upem);
            xs[2] = prlp2dotf89_fixed_to_px(c->x3, r->pixel_size, upem);
            ys[2] = prlp2dotf89_fixed_to_px(c->y3, r->pixel_size, upem); n = 3;
        }
        for (k = 0; k < n; ++k) {
            if (xs[k] < minx) minx = xs[k];
            if (xs[k] > maxx) maxx = xs[k];
            if (ys[k] < miny) miny = ys[k];
            if (ys[k] > maxy) maxy = ys[k];
            have = 1;
        }
    }
    g = &r->glyphs[r->glyph_count]; memset(g, 0, sizeof(*g));
    g->codepoint = codepoint; g->glyph_id = gid;
    g->advance_px = (short)prlp2dotf89_scale_units((int)path.advance_width, r->pixel_size, upem);
    if (g->advance_px <= 0) g->advance_px = (short)(r->pixel_size / 2);
    if (!have) { g->used = 1U; r->glyph_count++; if (out_glyph) *out_glyph = g; return 1; }
    w = maxx - minx + 2; h = maxy - miny + 2;
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    if (!prlp2dotf89_pack(r, w, h, &ax, &ay)) return 0;
    r->edge_count = 0U; cx = 0; cy = 0; sx = 0; sy = 0;
    for (i = 0U; i < path.count; ++i) {
        const otf_path_cmd *c;
        int x1, y1, x2, y2, x3, y3;
        c = &path.cmds[i];
        if (c->op == OTF_PATH_MOVE) {
            cx = prlp2dotf89_fixed_to_px(c->x1, r->pixel_size, upem);
            cy = prlp2dotf89_fixed_to_px(c->y1, r->pixel_size, upem); sx = cx; sy = cy;
        } else if (c->op == OTF_PATH_LINE) {
            x1 = prlp2dotf89_fixed_to_px(c->x1, r->pixel_size, upem);
            y1 = prlp2dotf89_fixed_to_px(c->y1, r->pixel_size, upem);
            if (!prlp2dotf89_add_edge(r, cx, maxy - cy, x1, maxy - y1)) return 0;
            cx = x1; cy = y1;
        } else if (c->op == OTF_PATH_CUBIC) {
            x1 = prlp2dotf89_fixed_to_px(c->x1, r->pixel_size, upem);
            y1 = prlp2dotf89_fixed_to_px(c->y1, r->pixel_size, upem);
            x2 = prlp2dotf89_fixed_to_px(c->x2, r->pixel_size, upem);
            y2 = prlp2dotf89_fixed_to_px(c->y2, r->pixel_size, upem);
            x3 = prlp2dotf89_fixed_to_px(c->x3, r->pixel_size, upem);
            y3 = prlp2dotf89_fixed_to_px(c->y3, r->pixel_size, upem);
            if (!prlp2dotf89_flatten_cubic(r, cx, maxy - cy, x1, maxy - y1, x2, maxy - y2, x3, maxy - y3)) return 0;
            cx = x3; cy = y3;
        } else if (c->op == OTF_PATH_CLOSE) {
            if (!prlp2dotf89_add_edge(r, cx, maxy - cy, sx, maxy - sy)) return 0;
            cx = sx; cy = sy;
        }
    }
    if (!prlp2dotf89_raster_edges(r, ax, ay, w, h, minx, 0)) return 0;
    g->atlas_x = (unsigned short)ax; g->atlas_y = (unsigned short)ay;
    g->w = (unsigned short)w; g->h = (unsigned short)h;
    g->bearing_x = (short)minx; g->bearing_top = (short)maxy;
    g->used = 1U; r->glyph_count++;
    if (out_glyph) *out_glyph = g;
    return 1;
}

int prlp2dotf89_measure_utf8(PRLP2DOTFRaster89 *r, const otf_font *font,
                         const char *text, int pixel_size,
                         int letter_spacing, int line_spacing,
                         int *out_w, int *out_h)
{
    const char *p;
    int line_w, max_w, lines;
    int line_h;
    if (!r || !font || !text || !out_w || !out_h || pixel_size <= 0) return 0;
    if (r->pixel_size != pixel_size) prlp2dotf89_reset(r, pixel_size);
    p = text; line_w = 0; max_w = 0; lines = 1;
    line_h = pixel_size + line_spacing; if (line_h < 1) line_h = 1;
    while (*p) {
        unsigned long cp;
        const PRLP2DOTF89_Glyph *g;
        if (*p == '\n') { ++p; if (line_w > max_w) max_w = line_w; line_w = 0; ++lines; continue; }
        cp = gwt_utf8_next(&p);
        if (!prlp2dotf89_ensure_glyph(r, font, cp, &g)) continue;
        line_w += g->advance_px + letter_spacing;
    }
    if (line_w > max_w) max_w = line_w;
    if (max_w > 0 && letter_spacing > 0) max_w -= letter_spacing;
    *out_w = max_w; *out_h = lines * line_h;
    return 1;
}
