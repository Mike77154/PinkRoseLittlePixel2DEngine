#include "gr_backend_portable.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ---------------- NULL backend ---------------- */

static void gr__null_submit(void *user, const GR_Command *cmd)
{
    (void)user;
    (void)cmd;
}

GR_BackendSubmit gr_backend_null(void)
{
    return gr__null_submit;
}

int gr_null_backend_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;
    gr_caps_init(out_caps);

    out_caps->family = GR_BACKEND_FAMILY_UNKNOWN;
    out_caps->supports_textures = 0;
    out_caps->supports_text = 0;
    out_caps->supports_scissor = 0;
    out_caps->supports_alpha = 0;
    out_caps->supports_additive = 0;
    out_caps->supports_rotate = 0;
    out_caps->supports_scale = 0;
    out_caps->supports_affine = 0;
    return 1;
}


/* --------------- SOFTWARE backend ------------- */

static gr_unum gr__clamp_u8(int x)
{
    if (x < 0) return 0u;
    if (x > 255) return 255u;
    return (gr_unum)x;
}


static gr_unum gr__blend_pixel(gr_unum dstv, GR_Color src, int mode)
{
    int sr, sg, sb, sa;
    int dr, dg, db, da;
    int out_r, out_g, out_b, out_a;
    GR_Color dst;
    GR_Color out;

    if (mode == GR_BLEND_OPAQUE)
        return src.value;

    dst.value = dstv;

    sr = (int)GR_COLOR_R(src);
    sg = (int)GR_COLOR_G(src);
    sb = (int)GR_COLOR_B(src);
    sa = (int)GR_COLOR_A(src);

    dr = (int)GR_COLOR_R(dst);
    dg = (int)GR_COLOR_G(dst);
    db = (int)GR_COLOR_B(dst);
    da = (int)GR_COLOR_A(dst);

    if (mode == GR_BLEND_ADD)
    {
        out_r = sr + dr;
        out_g = sg + dg;
        out_b = sb + db;
        out_a = sa + da;

        out.value = GR_COLOR_VALUE_RGBA(gr__clamp_u8(out_r), gr__clamp_u8(out_g), gr__clamp_u8(out_b), gr__clamp_u8(out_a));
        return out.value;
    }

    /* Alpha blend (source over) */
    if (sa >= 255)
        return src.value;
    if (sa <= 0)
        return dst.value;

    out_r = (sr * sa + dr * (255 - sa) + 127) / 255;
    out_g = (sg * sa + dg * (255 - sa) + 127) / 255;
    out_b = (sb * sa + db * (255 - sa) + 127) / 255;
    out_a = 255;

    out.value = GR_COLOR_VALUE_RGBA(gr__clamp_u8(out_r), gr__clamp_u8(out_g), gr__clamp_u8(out_b), gr__clamp_u8(out_a));
    return out.value;
}

static void gr__sw_plot(GR_SWBackend *sw, gr_num x, gr_num y, GR_Color color)
{
    long idx;
    if (!sw || !sw->pixels) return;
    if (x < 0 || y < 0) return;
    if (x >= sw->width || y >= sw->height) return;

    if (sw->scissor_enabled)
    {
        gr_num sx = sw->scissor.x;
        gr_num sy = sw->scissor.y;
        gr_num swd = sw->scissor.w;
        gr_num sh = sw->scissor.h;

        if (swd <= 0 || sh <= 0) return;
        if (x < sx || y < sy) return;
        if (x >= sx + swd) return;
        if (y >= sy + sh) return;
    }

    idx = (long)y * (long)sw->stride + (long)x;
    sw->pixels[idx] = gr__blend_pixel(sw->pixels[idx], color, sw->blend_mode);
}


static void gr__sw_clear(GR_SWBackend *sw, GR_Color color)
{
    long x, y;
    if (!sw || !sw->pixels) return;
    for (y = 0; y < (long)sw->height; ++y)
    {
        long row = y * (long)sw->stride;
        for (x = 0; x < (long)sw->width; ++x)
            sw->pixels[row + x] = color.value;
    }
}

/* ---------------- texturas (RAM) ---------------- */

static long gr__edge_fn(long ax, long ay, long bx, long by, long cx, long cy);

static void gr__sw_tex_free(GR_SWTexture *t)
{
    if (!t) return;
    if (t->data) free(t->data);
    t->data = 0;
    t->id = 0;
    t->width = 0;
    t->height = 0;
    t->format = GR_PIXFMT_RGBA8888;
    t->stride_bytes = 0;
}

static GR_SWTexture *gr__sw_find_tex(GR_SWBackend *sw, GR_TexId id)
{
    int i;
    if (!sw) return 0;
    for (i = 0; i < sw->tex_count; ++i)
        if (sw->textures[i].id == id)
            return &sw->textures[i];
    return 0;
}

static int gr__sw_ensure_tex_capacity(GR_SWBackend *sw, int add)
{
    int needed;
    int new_cap;
    GR_SWTexture *new_arr;

    if (!sw) return 0;
    if (add < 0) return 0;

    needed = sw->tex_count + add;
    if (needed <= sw->tex_capacity) return 1;

    new_cap = sw->tex_capacity ? sw->tex_capacity : 16;
    while (new_cap < needed)
        new_cap *= 2;

    new_arr = (GR_SWTexture*)realloc(sw->textures, (size_t)new_cap * sizeof(GR_SWTexture));
    if (!new_arr) return 0;

    sw->textures = new_arr;
    sw->tex_capacity = new_cap;
    return 1;
}

static void gr__sw_remove_tex_at(GR_SWBackend *sw, int idx)
{
    if (!sw) return;
    if (idx < 0 || idx >= sw->tex_count) return;

    gr__sw_tex_free(&sw->textures[idx]);

    if (idx != sw->tex_count - 1)
        sw->textures[idx] = sw->textures[sw->tex_count - 1];

    sw->tex_count--;
}

static void gr__sw_destroy_tex(GR_SWBackend *sw, GR_TexId id)
{
    int i;
    if (!sw) return;
    for (i = 0; i < sw->tex_count; ++i)
    {
        if (sw->textures[i].id == id)
        {
            gr__sw_remove_tex_at(sw, i);
            return;
        }
    }
}

static int gr__sw_handle_tex_create(GR_SWBackend *sw, const GR_Command *cmd)
{
    int bpp;
    size_t dst_stride;
    size_t total;
    const unsigned char *src;
    size_t src_stride;
    size_t row_copy;
    gr_num y;
    GR_SWTexture *t;

    if (!sw || !cmd) return 0;
    if (cmd->data.tex_create.tex_id <= 0) return 0;
    if (cmd->data.tex_create.width <= 0 || cmd->data.tex_create.height <= 0) return 0;

    bpp = gr_pixfmt_bytes_per_pixel(cmd->data.tex_create.format);
    if (bpp <= 0) return 0;

    /* reemplaza si existe */
    gr__sw_destroy_tex(sw, cmd->data.tex_create.tex_id);

    if (!gr__sw_ensure_tex_capacity(sw, 1)) return 0;

    t = &sw->textures[sw->tex_count];
    memset(t, 0, sizeof(*t));

    t->id = cmd->data.tex_create.tex_id;
    t->width = cmd->data.tex_create.width;
    t->height = cmd->data.tex_create.height;
    t->format = cmd->data.tex_create.format;

    t->stride_bytes = (int)((size_t)t->width * (size_t)bpp);
    dst_stride = (size_t)t->stride_bytes;
    total = dst_stride * (size_t)t->height;

    t->data = (unsigned char*)malloc(total);
    if (!t->data) return 0;

    src = (const unsigned char*)cmd->data.tex_create.pixels;
    src_stride = (cmd->data.tex_create.stride_bytes > 0) ? (size_t)cmd->data.tex_create.stride_bytes : dst_stride;

    if (src && cmd->data.tex_create.bytes)
    {
        row_copy = dst_stride;
        if (src_stride < row_copy) row_copy = src_stride;

        for (y = 0; y < t->height; ++y)
        {
            unsigned char *dst_row = t->data + (size_t)y * dst_stride;
            const unsigned char *src_row = src + (size_t)y * src_stride;

            memcpy(dst_row, src_row, row_copy);
            if (row_copy < dst_stride)
                memset(dst_row + row_copy, 0, dst_stride - row_copy);
        }
    }
    else
    {
        memset(t->data, 0, total);
    }

    sw->tex_count++;
    return 1;
}

static int gr__sw_handle_tex_update(GR_SWBackend *sw, const GR_Command *cmd)
{
    GR_SWTexture *t;
    int bpp;
    size_t dst_stride;
    size_t src_stride;
    size_t row_copy;
    const unsigned char *src_base;
    gr_num x, y, w, h;
    gr_num src_off_x, src_off_y;
    gr_num ry;

    if (!sw || !cmd) return 0;
    if (!cmd->data.tex_update.pixels || !cmd->data.tex_update.bytes) return 0;

    t = gr__sw_find_tex(sw, cmd->data.tex_update.tex_id);
    if (!t || !t->data) return 0;

    bpp = gr_pixfmt_bytes_per_pixel(t->format);
    if (bpp <= 0) return 0;

    x = cmd->data.tex_update.x;
    y = cmd->data.tex_update.y;
    w = cmd->data.tex_update.w;
    h = cmd->data.tex_update.h;

    if (w <= 0 || h <= 0) return 0;

    /* clip */
    src_off_x = 0;
    src_off_y = 0;

    if (x < 0) { src_off_x = -x; w += x; x = 0; }
    if (y < 0) { src_off_y = -y; h += y; y = 0; }

    if (x >= t->width || y >= t->height) return 0;

    if (x + w > t->width) w = t->width - x;
    if (y + h > t->height) h = t->height - y;

    if (w <= 0 || h <= 0) return 0;

    dst_stride = (size_t)t->stride_bytes;
    src_stride = (cmd->data.tex_update.stride_bytes > 0) ? (size_t)cmd->data.tex_update.stride_bytes : (size_t)w * (size_t)bpp;
    row_copy = (size_t)w * (size_t)bpp;

    src_base = (const unsigned char*)cmd->data.tex_update.pixels;
    src_base += (size_t)src_off_y * src_stride + (size_t)src_off_x * (size_t)bpp;

    for (ry = 0; ry < h; ++ry)
    {
        const unsigned char *src_row = src_base + (size_t)ry * src_stride;
        unsigned char *dst_row = t->data + (size_t)(y + ry) * dst_stride + (size_t)x * (size_t)bpp;
        memcpy(dst_row, src_row, row_copy);
    }

    return 1;
}

static GR_Color gr__sw_sample_texel(const GR_SWTexture *t, int u, int v)
{
    GR_Color out;
    out.value = GR_COLOR_VALUE_RGBA(255, 0, 255, 255);

    if (!t || !t->data) return out;
    if (t->width <= 0 || t->height <= 0) return out;

    if (u < 0) u = 0;
    if (v < 0) v = 0;
    if (u >= (int)t->width)  u = (int)t->width - 1;
    if (v >= (int)t->height) v = (int)t->height - 1;

    if (t->format == GR_PIXFMT_RGBA8888)
    {
        const unsigned char *p = t->data + (size_t)v * (size_t)t->stride_bytes + (size_t)u * 4u;
        out.value = GR_COLOR_VALUE_RGBA(p[0], p[1], p[2], p[3]);
        return out;
    }
    else if (t->format == GR_PIXFMT_RGB565)
    {
        const unsigned char *p = t->data + (size_t)v * (size_t)t->stride_bytes + (size_t)u * 2u;
        unsigned int vv = (unsigned int)p[0] | ((unsigned int)p[1] << 8);
        unsigned int r5 = (vv >> 11) & 31u;
        unsigned int g6 = (vv >> 5) & 63u;
        unsigned int b5 = (vv >> 0) & 31u;

        unsigned char r8 = (unsigned char)((r5 * 255u + 15u) / 31u);
        unsigned char g8 = (unsigned char)((g6 * 255u + 31u) / 63u);
        unsigned char b8 = (unsigned char)((b5 * 255u + 15u) / 31u);

        out.value = GR_COLOR_VALUE_RGBA(r8, g8, b8, 255);
        return out;
    }
    else /* INDEX8 debug */
    {
        const unsigned char *p = t->data + (size_t)v * (size_t)t->stride_bytes + (size_t)u;
        unsigned char c = *p;
        out.value = GR_COLOR_VALUE_RGBA(c, c, c, 255);
        return out;
    }
}

/* Triangle raster texturizado: barycentric + interpolación afín */
static void gr__sw_fill_tri_tex(GR_SWBackend *sw, const GR_SWTexture *tex,
                                const GR_Vertex *va, const GR_Vertex *vb, const GR_Vertex *vc)
{
    long minx, maxx, miny, maxy;
    long x, y;
    long ax, ay, bx, by, cx, cy;
    long area;

    ax = (long)va->x; ay = (long)va->y;
    bx = (long)vb->x; by = (long)vb->y;
    cx = (long)vc->x; cy = (long)vc->y;

    minx = ax; if (bx < minx) minx = bx; if (cx < minx) minx = cx;
    maxx = ax; if (bx > maxx) maxx = bx; if (cx > maxx) maxx = cx;
    miny = ay; if (by < miny) miny = by; if (cy < miny) miny = cy;
    maxy = ay; if (by > maxy) maxy = by; if (cy > maxy) maxy = cy;

    if (sw->scissor_enabled)
    {
        long sx0 = (long)sw->scissor.x;
        long sy0 = (long)sw->scissor.y;
        long sx1 = sx0 + (long)sw->scissor.w - 1;
        long sy1 = sy0 + (long)sw->scissor.h - 1;

        if (sx0 > minx) minx = sx0;
        if (sy0 > miny) miny = sy0;
        if (sx1 < maxx) maxx = sx1;
        if (sy1 < maxy) maxy = sy1;
    }

    if (minx < 0) minx = 0;
    if (miny < 0) miny = 0;
    if (maxx >= (long)sw->width)  maxx = (long)sw->width - 1;
    if (maxy >= (long)sw->height) maxy = (long)sw->height - 1;

    area = gr__edge_fn(ax, ay, bx, by, cx, cy);
    if (area == 0) return;

    for (y = miny; y <= maxy; ++y)
    {
        for (x = minx; x <= maxx; ++x)
        {
            long w0 = gr__edge_fn(bx, by, cx, cy, x, y);
            long w1 = gr__edge_fn(cx, cy, ax, ay, x, y);
            long w2 = gr__edge_fn(ax, ay, bx, by, x, y);

            if (area < 0)
            {
                w0 = -w0; w1 = -w1; w2 = -w2;
            }

            if (w0 >= 0 && w1 >= 0 && w2 >= 0)
            {
                double invA = 1.0 / (double)(area < 0 ? -area : area);
                double a = (double)w0 * invA;
                double b = (double)w1 * invA;
                double c = (double)w2 * invA;

                double uu = a * (double)va->u + b * (double)vb->u + c * (double)vc->u;
                double vv = a * (double)va->v + b * (double)vb->v + c * (double)vc->v;

                int tu = (int)(uu + (uu >= 0 ? 0.5 : -0.5));
                int tv = (int)(vv + (vv >= 0 ? 0.5 : -0.5));

                GR_Color texc = gr__sw_sample_texel(tex, tu, tv);

                /* interpolamos color del vértice y modulamos */
                double cr = a * (double)GR_COLOR_R(va->color) + b * (double)GR_COLOR_R(vb->color) + c * (double)GR_COLOR_R(vc->color);
                double cg = a * (double)GR_COLOR_G(va->color) + b * (double)GR_COLOR_G(vb->color) + c * (double)GR_COLOR_G(vc->color);
                double cb = a * (double)GR_COLOR_B(va->color) + b * (double)GR_COLOR_B(vb->color) + c * (double)GR_COLOR_B(vc->color);
                double ca = a * (double)GR_COLOR_A(va->color) + b * (double)GR_COLOR_A(vb->color) + c * (double)GR_COLOR_A(vc->color);

                int tr = (int)GR_COLOR_R(texc);
                int tg = (int)GR_COLOR_G(texc);
                int tb = (int)GR_COLOR_B(texc);
                int ta = (int)GR_COLOR_A(texc);

                int out_r = (int)((double)tr * cr / 255.0 + 0.5);
                int out_g = (int)((double)tg * cg / 255.0 + 0.5);
                int out_b = (int)((double)tb * cb / 255.0 + 0.5);
                int out_a = (int)((double)ta * ca / 255.0 + 0.5);

                GR_Color outc;
                outc.value = GR_COLOR_VALUE_RGBA(gr__clamp_u8(out_r), gr__clamp_u8(out_g), gr__clamp_u8(out_b), gr__clamp_u8(out_a));
                gr__sw_plot(sw, (gr_num)x, (gr_num)y, outc);
            }
        }
    }
}


/* Transformación 2D afín FIXED 16.16 */
static void gr__sw_xform(const GR_SWBackend *sw, gr_num x, gr_num y, gr_num *ox, gr_num *oy)
{
    if (!sw || !ox || !oy) return;

    if (!sw->transform_enabled)
    {
        *ox = x;
        *oy = y;
        return;
    }

    /* Convertimos a double para evitar overflow de long */
    {
        double m0 = sw->transform[0] / (double)GR_FIXED_ONE;
        double m1 = sw->transform[1] / (double)GR_FIXED_ONE;
        double m2 = sw->transform[2] / (double)GR_FIXED_ONE;
        double m3 = sw->transform[3] / (double)GR_FIXED_ONE;
        double m4 = sw->transform[4] / (double)GR_FIXED_ONE;
        double m5 = sw->transform[5] / (double)GR_FIXED_ONE;

        double fx = m0 * (double)x + m2 * (double)y + m4;
        double fy = m1 * (double)x + m3 * (double)y + m5;

        if (fx >= 0) *ox = (gr_num)(fx + 0.5);
        else         *ox = (gr_num)(fx - 0.5);

        if (fy >= 0) *oy = (gr_num)(fy + 0.5);
        else         *oy = (gr_num)(fy - 0.5);
    }
}

/* Bresenham line */
static void gr__sw_line(GR_SWBackend *sw, gr_num x0, gr_num y0, gr_num x1, gr_num y1, GR_Color color)
{
    gr_num dx, sx, dy, sy, err, e2;

    dx = (x0 < x1) ? (x1 - x0) : (x0 - x1);
    sx = (x0 < x1) ? 1 : -1;
    dy = (y0 < y1) ? (y1 - y0) : (y0 - y1);
    sy = (y0 < y1) ? 1 : -1;

    err = (dx > dy ? dx : -dy) / 2;

    for (;;)
    {
        gr__sw_plot(sw, x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        e2 = err;
        if (e2 > -dx) { err -= dy; x0 += sx; }
        if (e2 <  dy) { err += dx; y0 += sy; }
    }
}

static void gr__sw_rect(GR_SWBackend *sw, gr_num x0, gr_num y0, gr_num x1, gr_num y1, GR_Color color)
{
    gr__sw_line(sw, x0, y0, x1, y0, color);
    gr__sw_line(sw, x1, y0, x1, y1, color);
    gr__sw_line(sw, x1, y1, x0, y1, color);
    gr__sw_line(sw, x0, y1, x0, y0, color);
}

static void gr__sw_fill_rect(GR_SWBackend *sw, gr_num x0, gr_num y0, gr_num x1, gr_num y1, GR_Color color)
{
    gr_num x, y;
    gr_num minx = x0 < x1 ? x0 : x1;
    gr_num maxx = x0 < x1 ? x1 : x0;
    gr_num miny = y0 < y1 ? y0 : y1;
    gr_num maxy = y0 < y1 ? y1 : y0;

    for (y = miny; y <= maxy; ++y)
        for (x = minx; x <= maxx; ++x)
            gr__sw_plot(sw, x, y, color);
}

/* Triangle raster: simple barycentric with bounding box (no perspective) */
static long gr__edge_fn(long ax, long ay, long bx, long by, long cx, long cy)
{
    return (cx - ax) * (by - ay) - (cy - ay) * (bx - ax);
}

static void gr__sw_fill_tri(GR_SWBackend *sw, gr_num x0, gr_num y0, gr_num x1, gr_num y1, gr_num x2, gr_num y2, GR_Color color)
{
    long minx, maxx, miny, maxy;
    long x, y;
    long ax, ay, bx, by, cx, cy;
    long area;

    ax = (long)x0; ay = (long)y0;
    bx = (long)x1; by = (long)y1;
    cx = (long)x2; cy = (long)y2;

    minx = ax; if (bx < minx) minx = bx; if (cx < minx) minx = cx;
    maxx = ax; if (bx > maxx) maxx = bx; if (cx > maxx) maxx = cx;
    miny = ay; if (by < miny) miny = by; if (cy < miny) miny = cy;
    maxy = ay; if (by > maxy) maxy = by; if (cy > maxy) maxy = cy;

    if (minx < 0) minx = 0;
    if (miny < 0) miny = 0;
    if (maxx >= (long)sw->width)  maxx = (long)sw->width - 1;
    if (maxy >= (long)sw->height) maxy = (long)sw->height - 1;

    area = gr__edge_fn(ax, ay, bx, by, cx, cy);
    if (area == 0) return;

    for (y = miny; y <= maxy; ++y)
    {
        for (x = minx; x <= maxx; ++x)
        {
            long w0 = gr__edge_fn(bx, by, cx, cy, x, y);
            long w1 = gr__edge_fn(cx, cy, ax, ay, x, y);
            long w2 = gr__edge_fn(ax, ay, bx, by, x, y);

            if (area < 0)
            {
                w0 = -w0; w1 = -w1; w2 = -w2;
            }

            if (w0 >= 0 && w1 >= 0 && w2 >= 0)
                gr__sw_plot(sw, (gr_num)x, (gr_num)y, color);
        }
    }
}

/* Circle: midpoint (outline) + naive fill */
static void gr__sw_circle(GR_SWBackend *sw, gr_num cx, gr_num cy, gr_num r, int filled, GR_Color color)
{
    gr_num x = r;
    gr_num y = 0;
    gr_num err = 0;

    if (r <= 0) return;

    while (x >= y)
    {
        if (!filled)
        {
            gr__sw_plot(sw, cx + x, cy + y, color);
            gr__sw_plot(sw, cx + y, cy + x, color);
            gr__sw_plot(sw, cx - y, cy + x, color);
            gr__sw_plot(sw, cx - x, cy + y, color);
            gr__sw_plot(sw, cx - x, cy - y, color);
            gr__sw_plot(sw, cx - y, cy - x, color);
            gr__sw_plot(sw, cx + y, cy - x, color);
            gr__sw_plot(sw, cx + x, cy - y, color);
        }
        else
        {
            /* fill scanlines */
            gr__sw_fill_rect(sw, cx - x, cy + y, cx + x, cy + y, color);
            gr__sw_fill_rect(sw, cx - y, cy + x, cx + y, cy + x, color);
            gr__sw_fill_rect(sw, cx - x, cy - y, cx + x, cy - y, color);
            gr__sw_fill_rect(sw, cx - y, cy - x, cx + y, cy - x, color);
        }

        if (err <= 0) { y += 1; err += 2*y + 1; }
        if (err > 0)  { x -= 1; err -= 2*x + 1; }
    }
}

/* --------- Texto: fuente 5x7 minimal --------- */

typedef struct GR__Glyph5x7 { char c; unsigned char rows[7]; } GR__Glyph5x7;

/* Cada fila: 5 bits (bit4 = izquierda, bit0 = derecha) */
static const GR__Glyph5x7 gr__font[] = {
    /* space */
    { ' ', {0,0,0,0,0,0,0} },

    /* punctuation */
    { '!', {0x04,0x04,0x04,0x04,0x04,0x00,0x04} },
    { '.', {0x00,0x00,0x00,0x00,0x00,0x06,0x06} },
    { ',', {0x00,0x00,0x00,0x00,0x00,0x06,0x04} },
    { ':', {0x00,0x06,0x06,0x00,0x06,0x06,0x00} },
    { '?', {0x0E,0x11,0x01,0x02,0x04,0x00,0x04} },
    { '-', {0x00,0x00,0x00,0x1F,0x00,0x00,0x00} },
    { '_', {0x00,0x00,0x00,0x00,0x00,0x00,0x1F} },
    { '/', {0x01,0x02,0x04,0x08,0x10,0x00,0x00} },

    /* digits 0-9 */
    { '0', {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E} },
    { '1', {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E} },
    { '2', {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F} },
    { '3', {0x0E,0x11,0x01,0x06,0x01,0x11,0x0E} },
    { '4', {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02} },
    { '5', {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E} },
    { '6', {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E} },
    { '7', {0x1F,0x01,0x02,0x04,0x08,0x08,0x08} },
    { '8', {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E} },
    { '9', {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C} },

    /* uppercase A-Z */
    { 'A', {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11} },
    { 'B', {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E} },
    { 'C', {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E} },
    { 'D', {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C} },
    { 'E', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F} },
    { 'F', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10} },
    { 'G', {0x0E,0x11,0x10,0x17,0x11,0x11,0x0E} },
    { 'H', {0x11,0x11,0x11,0x1F,0x11,0x11,0x11} },
    { 'I', {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E} },
    { 'J', {0x07,0x02,0x02,0x02,0x12,0x12,0x0C} },
    { 'K', {0x11,0x12,0x14,0x18,0x14,0x12,0x11} },
    { 'L', {0x10,0x10,0x10,0x10,0x10,0x10,0x1F} },
    { 'M', {0x11,0x1B,0x15,0x11,0x11,0x11,0x11} },
    { 'N', {0x11,0x19,0x15,0x13,0x11,0x11,0x11} },
    { 'O', {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E} },
    { 'P', {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10} },
    { 'Q', {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D} },
    { 'R', {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11} },
    { 'S', {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E} },
    { 'T', {0x1F,0x04,0x04,0x04,0x04,0x04,0x04} },
    { 'U', {0x11,0x11,0x11,0x11,0x11,0x11,0x0E} },
    { 'V', {0x11,0x11,0x11,0x11,0x0A,0x0A,0x04} },
    { 'W', {0x11,0x11,0x11,0x11,0x15,0x1B,0x11} },
    { 'X', {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11} },
    { 'Y', {0x11,0x11,0x0A,0x04,0x04,0x04,0x04} },
    { 'Z', {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F} },

    { 0, {0,0,0,0,0,0,0} }
};

static const unsigned char *gr__glyph_rows(char c)
{
    int i;
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);

    for (i = 0; gr__font[i].c != 0; ++i)
    {
        if (gr__font[i].c == c) return gr__font[i].rows;
    }
    return gr__font[5].rows; /* '?' */
}

static void gr__sw_draw_char(GR_SWBackend *sw, char c, gr_num x, gr_num y, GR_Color color)
{
    const unsigned char *rows;
    int ry;
    rows = gr__glyph_rows(c);

    for (ry = 0; ry < 7; ++ry)
    {
        unsigned char bits = rows[ry];
        int rx;
        for (rx = 0; rx < 5; ++rx)
        {
            int mask = 1 << (4 - rx);
            if (bits & mask)
                gr__sw_plot(sw, x + rx, y + ry, color);
        }
    }
}

static void gr__sw_draw_text(GR_SWBackend *sw, const char *text, gr_num x, gr_num y, GR_Color color)
{
    gr_num penx = x;
    const char *p = text ? text : "";
    while (*p)
    {
        if (*p == '\n') { penx = x; y += 8; ++p; continue; }
        gr__sw_draw_char(sw, *p, penx, y, color);
        penx += 6;
        ++p;
    }
}

/* ---------------- submit ---------------- */

void gr_sw_backend_init(GR_SWBackend *sw, gr_num width, gr_num height, gr_unum *pixels, int stride)
{
    if (!sw) return;
    sw->width = width;
    sw->height = height;
    sw->pixels = pixels;
    sw->stride = (stride > 0) ? stride : (int)width;

    sw->blend_mode = GR_BLEND_OPAQUE;
    sw->transform[0] = GR_FIXED_ONE; sw->transform[1] = 0;
    sw->transform[2] = 0;          sw->transform[3] = GR_FIXED_ONE;
    sw->transform[4] = 0;          sw->transform[5] = 0;
    sw->transform_enabled = 0;

    sw->scissor_enabled = 0;
    sw->scissor.x = 0;
    sw->scissor.y = 0;
    sw->scissor.w = 0;
    sw->scissor.h = 0;

    sw->textures = 0;
    sw->tex_count = 0;
    sw->tex_capacity = 0;
}


void gr_sw_backend_set_target(GR_SWBackend *sw, gr_unum *pixels, int stride)
{
    if (!sw) return;
    sw->pixels = pixels;
    if (stride > 0) sw->stride = stride;
}


void gr_sw_backend_shutdown(GR_SWBackend *sw)
{
    int i;
    if (!sw) return;

    for (i = 0; i < sw->tex_count; ++i)
        gr__sw_tex_free(&sw->textures[i]);

    free(sw->textures);
    sw->textures = 0;
    sw->tex_count = 0;
    sw->tex_capacity = 0;
}


static void gr__sw_submit(void *user, const GR_Command *cmd)
{
    GR_SWBackend *sw;
    if (!user || !cmd) return;
    sw = (GR_SWBackend*)user;

    switch (cmd->type)
    {
    case GR_CMD_CLEAR:
        gr__sw_clear(sw, cmd->data.clear.color);
        break;

    case GR_CMD_SET_BLEND:
        sw->blend_mode = cmd->data.blend.mode;
        break;

    case GR_CMD_SET_TRANSFORM:
        memcpy(sw->transform, cmd->data.transform.m, sizeof(sw->transform));
        sw->transform_enabled = 1;
        break;

    case GR_CMD_SET_SCISSOR:
        sw->scissor = cmd->data.scissor.rect;
        sw->scissor_enabled = 1;
        break;

    case GR_CMD_CLEAR_SCISSOR:
        sw->scissor_enabled = 0;
        break;

    case GR_CMD_TEX_CREATE:
        (void)gr__sw_handle_tex_create(sw, cmd);
        break;

    case GR_CMD_TEX_UPDATE:
        (void)gr__sw_handle_tex_update(sw, cmd);
        break;

    case GR_CMD_TEX_DESTROY:
        gr__sw_destroy_tex(sw, cmd->data.tex_destroy.tex_id);
        break;

    case GR_CMD_SET_LAYER:
        /* El rasterizador software ignora capas por defecto (orden = FIFO). */
        (void)0;
        break;

    case GR_CMD_TEXT:
        {
            gr_num tx, ty;
            gr__sw_xform(sw, cmd->data.text.x, cmd->data.text.y, &tx, &ty);
            gr__sw_draw_text(sw, cmd->data.text.text, tx, ty, cmd->data.text.color);
        }
        break;

    case GR_CMD_PRIMITIVE:
        {
            GR_PrimitiveType prim = cmd->data.primitive.prim;
            int filled = cmd->data.primitive.filled;
            GR_Color color = cmd->data.primitive.v[0].color;

            /* Transformamos los vértices relevantes */
            gr_num x0,y0,x1,y1,x2,y2,x3,y3;

            x0 = cmd->data.primitive.v[0].x; y0 = cmd->data.primitive.v[0].y;
            x1 = cmd->data.primitive.v[1].x; y1 = cmd->data.primitive.v[1].y;
            x2 = cmd->data.primitive.v[2].x; y2 = cmd->data.primitive.v[2].y;
            x3 = cmd->data.primitive.v[3].x; y3 = cmd->data.primitive.v[3].y;

            gr__sw_xform(sw, x0, y0, &x0, &y0);
            gr__sw_xform(sw, x1, y1, &x1, &y1);
            gr__sw_xform(sw, x2, y2, &x2, &y2);
            gr__sw_xform(sw, x3, y3, &x3, &y3);

            if (prim == GR_PRIM_POINT)
            {
                gr__sw_plot(sw, x0, y0, color);
            }
            else if (prim == GR_PRIM_LINE)
            {
                gr__sw_line(sw, x0, y0, x1, y1, color);
            }
            else if (prim == GR_PRIM_RECT)
            {
                if (!filled)
                    gr__sw_rect(sw, x0, y0, x2, y2, color);
                else
                {
                    /* si hay transform (rot/scale), tratamos el rect como quad */
                    if (sw->transform_enabled)
                    {
                        gr__sw_fill_tri(sw, x0,y0, x1,y1, x2,y2, color);
                        gr__sw_fill_tri(sw, x0,y0, x2,y2, x3,y3, color);
                    }
                    else
                        gr__sw_fill_rect(sw, x0, y0, x2, y2, color);
                }
            }
            else if (prim == GR_PRIM_TRI)
            {
                if (!filled)
                {
                    gr__sw_line(sw, x0,y0, x1,y1, color);
                    gr__sw_line(sw, x1,y1, x2,y2, color);
                    gr__sw_line(sw, x2,y2, x0,y0, color);
                }
                else
                    gr__sw_fill_tri(sw, x0,y0, x1,y1, x2,y2, color);
            }
            else if (prim == GR_PRIM_QUAD)
            {
                if (!filled)
                {
                    gr__sw_line(sw, x0,y0, x1,y1, color);
                    gr__sw_line(sw, x1,y1, x2,y2, color);
                    gr__sw_line(sw, x2,y2, x3,y3, color);
                    gr__sw_line(sw, x3,y3, x0,y0, color);
                }
                else
                {
                    gr__sw_fill_tri(sw, x0,y0, x1,y1, x2,y2, color);
                    gr__sw_fill_tri(sw, x0,y0, x2,y2, x3,y3, color);
                }
            }
            else if (prim == GR_PRIM_CIRCLE)
            {
                /* En este protocolo: v0=center, v1.x = radius */
                gr_num cx = cmd->data.primitive.v[0].x;
                gr_num cy = cmd->data.primitive.v[0].y;
                gr_num r  = cmd->data.primitive.v[1].x;
                gr__sw_xform(sw, cx, cy, &cx, &cy);
                gr__sw_circle(sw, cx, cy, r, filled, color);
            }
        }
        break;

    case GR_CMD_POLYGON:
        {
            const GR_Vertex *v = cmd->data.polygon.verts;
            int n = cmd->data.polygon.count;
            int i;
            if (!v || n < 3) break;

            /* Triangulación fan (0,i,i+1) */
            for (i = 1; i < n - 1; ++i)
            {
                gr_num x0,y0,x1,y1,x2,y2;
                GR_Color col = v[0].color;
                x0 = v[0].x; y0 = v[0].y;
                x1 = v[i].x; y1 = v[i].y;
                x2 = v[i+1].x; y2 = v[i+1].y;

                gr__sw_xform(sw, x0, y0, &x0, &y0);
                gr__sw_xform(sw, x1, y1, &x1, &y1);
                gr__sw_xform(sw, x2, y2, &x2, &y2);

                gr__sw_fill_tri(sw, x0,y0, x1,y1, x2,y2, col);
            }
        }
        break;

    case GR_CMD_SPRITE:
        {
            const GR_SWTexture *tex;
            GR_Vertex v[4];

            tex = gr__sw_find_tex(sw, cmd->data.sprite.tex_id);

            v[0] = cmd->data.sprite.v[0];
            v[1] = cmd->data.sprite.v[1];
            v[2] = cmd->data.sprite.v[2];
            v[3] = cmd->data.sprite.v[3];

            /* Transformamos posiciones (u/v se quedan en texel units) */
            gr__sw_xform(sw, v[0].x, v[0].y, &v[0].x, &v[0].y);
            gr__sw_xform(sw, v[1].x, v[1].y, &v[1].x, &v[1].y);
            gr__sw_xform(sw, v[2].x, v[2].y, &v[2].x, &v[2].y);
            gr__sw_xform(sw, v[3].x, v[3].y, &v[3].x, &v[3].y);

            if (tex && tex->data)
            {
                gr__sw_fill_tri_tex(sw, tex, &v[0], &v[1], &v[2]);
                gr__sw_fill_tri_tex(sw, tex, &v[0], &v[2], &v[3]);
            }
            else
            {
                /* fallback: quad sólido usando color del v0 */
                GR_Color col = v[0].color;
                gr__sw_fill_tri(sw, v[0].x,v[0].y, v[1].x,v[1].y, v[2].x,v[2].y, col);
                gr__sw_fill_tri(sw, v[0].x,v[0].y, v[2].x,v[2].y, v[3].x,v[3].y, col);
            }
        }
        break;

    default:
        break;
    }
}

GR_BackendSubmit gr_backend_sw(void)
{
    return gr__sw_submit;
}

int gr_sw_backend_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) return 0;

    gr_caps_make_framebuffer(out_caps);

    /* Ajustes según target actual */
    return 1;
}


int gr_sw_write_ppm(const GR_SWBackend *sw, const char *path)
{
    FILE *f;
    long x, y;

    if (!sw || !sw->pixels || !path) return 0;

    f = fopen(path, "wb");
    if (!f) return 0;

    /* P6 binary */
    fprintf(f, "P6\n%ld %ld\n255\n", (long)sw->width, (long)sw->height);

    for (y = 0; y < (long)sw->height; ++y)
    {
        long row = y * (long)sw->stride;
        for (x = 0; x < (long)sw->width; ++x)
        {
            GR_Color c;
            unsigned char rgb[3];
            c.value = sw->pixels[row + x];

            rgb[0] = (unsigned char)GR_COLOR_R(c);
            rgb[1] = (unsigned char)GR_COLOR_G(c);
            rgb[2] = (unsigned char)GR_COLOR_B(c);

            if (fwrite(rgb, 1, 3, f) != 3)
            {
                fclose(f);
                return 0;
            }
        }
    }

    fclose(f);
    return 1;
}
