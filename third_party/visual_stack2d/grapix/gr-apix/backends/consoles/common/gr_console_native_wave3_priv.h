#ifndef GR_CONSOLE_NATIVE_WAVE3_PRIV_H
#define GR_CONSOLE_NATIVE_WAVE3_PRIV_H

#include "gr_console_native_wave3.h"
#include "gr_console_native_wave2_priv.h"

#include <string.h>

#ifndef GR__UNUSED_FN
#  if defined(__GNUC__) || defined(__clang__)
#    define GR__UNUSED_FN __attribute__((unused))
#  else
#    define GR__UNUSED_FN
#  endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define GR__WAVE3_SNES_W 256
#define GR__WAVE3_SNES_H 224
#define GR__WAVE3_SNES_TILE_W 32
#define GR__WAVE3_SNES_TILE_H 28
#define GR__WAVE3_SNES_TILE_COUNT (GR__WAVE3_SNES_TILE_W * GR__WAVE3_SNES_TILE_H)
#define GR__WAVE3_SNES_TILE_BYTES 64
#define GR__WAVE3_SNES_MAP_BYTES (GR__WAVE3_SNES_TILE_COUNT * 2)
#define GR__WAVE3_SNES_GFX_BYTES (GR__WAVE3_SNES_TILE_COUNT * GR__WAVE3_SNES_TILE_BYTES)

#define GR__WAVE3_MD_W 320
#define GR__WAVE3_MD_H 224
#define GR__WAVE3_MD_TILE_W 40
#define GR__WAVE3_MD_TILE_H 28
#define GR__WAVE3_MD_TILE_COUNT (GR__WAVE3_MD_TILE_W * GR__WAVE3_MD_TILE_H)
#define GR__WAVE3_MD_TILE_BYTES 32
#define GR__WAVE3_MD_GFX_BYTES (GR__WAVE3_MD_TILE_COUNT * GR__WAVE3_MD_TILE_BYTES)

#define GR__WAVE3_SATURN_W 320
#define GR__WAVE3_SATURN_H 240
#define GR__WAVE3_SATURN_STRIDE 512


static GR__UNUSED_FN void gr__wave3_choose_letterbox(int native_w,
                                       int native_h,
                                       int src_w,
                                       int src_h,
                                       int *out_x,
                                       int *out_y,
                                       int *out_w,
                                       int *out_h)
{
    long scaled_w;
    long scaled_h;
    int fit_w;
    int fit_h;

    if (!out_x || !out_y || !out_w || !out_h) return;

    *out_x = 0;
    *out_y = 0;
    *out_w = 0;
    *out_h = 0;

    if (native_w <= 0 || native_h <= 0 || src_w <= 0 || src_h <= 0)
        return;

    scaled_w = (long)native_w * (long)src_h;
    scaled_h = (long)native_h * (long)src_w;

    if (scaled_w <= scaled_h) {
        fit_w = native_w;
        fit_h = (int)(((long)native_w * (long)src_h) / (long)src_w);
        if (fit_h <= 0) fit_h = 1;
        if (fit_h > native_h) fit_h = native_h;
    } else {
        fit_h = native_h;
        fit_w = (int)(((long)native_h * (long)src_w) / (long)src_h);
        if (fit_w <= 0) fit_w = 1;
        if (fit_w > native_w) fit_w = native_w;
    }

    *out_w = fit_w;
    *out_h = fit_h;
    *out_x = (native_w - fit_w) / 2;
    *out_y = (native_h - fit_h) / 2;
}

static GR__UNUSED_FN void gr__wave3_clear_u16(unsigned short *dst,
                                int dst_w,
                                int dst_h,
                                int dst_stride_pixels,
                                unsigned short fill)
{
    int x;
    int y;
    if (!dst || dst_w <= 0 || dst_h <= 0 || dst_stride_pixels <= 0)
        return;
    for (y = 0; y < dst_h; ++y) {
        unsigned short *row = dst + (long)y * (long)dst_stride_pixels;
        for (x = 0; x < dst_w; ++x) row[x] = fill;
    }
}

static GR__UNUSED_FN void gr__wave3_blit_letterbox_rgb565(unsigned short *dst,
                                            int dst_w,
                                            int dst_h,
                                            int dst_stride_pixels,
                                            const gr_unum *src,
                                            int src_w,
                                            int src_h,
                                            int src_stride_pixels,
                                            int *out_x,
                                            int *out_y,
                                            int *out_w,
                                            int *out_h)
{
    int px;
    int py;
    int pw;
    int ph;
    int x;
    int y;

    if (!dst || !src) return;

    gr__wave3_choose_letterbox(dst_w, dst_h, src_w, src_h, &px, &py, &pw, &ph);
    gr__wave3_clear_u16(dst, dst_w, dst_h, dst_stride_pixels, 0u);

    for (y = 0; y < ph; ++y) {
        int sy = (y * src_h) / ph;
        unsigned short *dst_row = dst + (long)(py + y) * (long)dst_stride_pixels + px;
        const gr_unum *src_row = src + (long)sy * (long)src_stride_pixels;
        for (x = 0; x < pw; ++x) {
            int sx = (x * src_w) / pw;
            dst_row[x] = gr__wave1_abgr_to_rgb565(src_row[sx]);
        }
    }

    if (out_x) *out_x = px;
    if (out_y) *out_y = py;
    if (out_w) *out_w = pw;
    if (out_h) *out_h = ph;
}

static GR__UNUSED_FN void gr__wave3_blit_letterbox_rgba5551(unsigned short *dst,
                                              int dst_w,
                                              int dst_h,
                                              int dst_stride_pixels,
                                              const gr_unum *src,
                                              int src_w,
                                              int src_h,
                                              int src_stride_pixels,
                                              int *out_x,
                                              int *out_y,
                                              int *out_w,
                                              int *out_h)
{
    int px;
    int py;
    int pw;
    int ph;
    int x;
    int y;

    if (!dst || !src) return;

    gr__wave3_choose_letterbox(dst_w, dst_h, src_w, src_h, &px, &py, &pw, &ph);
    gr__wave3_clear_u16(dst, dst_w, dst_h, dst_stride_pixels, 0u);

    for (y = 0; y < ph; ++y) {
        int sy = (y * src_h) / ph;
        unsigned short *dst_row = dst + (long)(py + y) * (long)dst_stride_pixels + px;
        const gr_unum *src_row = src + (long)sy * (long)src_stride_pixels;
        for (x = 0; x < pw; ++x) {
            int sx = (x * src_w) / pw;
            dst_row[x] = gr__wave1_abgr_to_rgba5551(src_row[sx]);
        }
    }

    if (out_x) *out_x = px;
    if (out_y) *out_y = py;
    if (out_w) *out_w = pw;
    if (out_h) *out_h = ph;
}


static GR__UNUSED_FN unsigned short gr__wave3_rgb_to_bgr555(unsigned long r, unsigned long g, unsigned long b)
{
    return (unsigned short)(((b >> 3) << 10) |
                            ((g >> 3) << 5) |
                            (r >> 3));
}

static GR__UNUSED_FN unsigned char gr__wave3_abgr_to_index332(gr_unum pixel)
{
    unsigned long r = (unsigned long)(pixel & 0xFFu);
    unsigned long g = (unsigned long)((pixel >> 8) & 0xFFu);
    unsigned long b = (unsigned long)((pixel >> 16) & 0xFFu);
    return (unsigned char)((((unsigned char)(r >> 5)) << 5) |
                           (((unsigned char)(g >> 5)) << 2) |
                           ((unsigned char)(b >> 6)));
}

static GR__UNUSED_FN unsigned char gr__wave3_abgr_to_md_index(gr_unum pixel)
{
    unsigned long r = (unsigned long)(pixel & 0xFFu);
    unsigned long g = (unsigned long)((pixel >> 8) & 0xFFu);
    unsigned long b = (unsigned long)((pixel >> 16) & 0xFFu);
    unsigned char idx = 0;
    unsigned long luminance = (r * 3u) + (g * 4u) + b;

    if (luminance >= 1024u) idx |= 8u;
    if (r >= 96u) idx |= 4u;
    if (g >= 96u) idx |= 2u;
    if (b >= 96u) idx |= 1u;
    return idx;
}

static GR__UNUSED_FN unsigned short gr__wave3_md_rgb333(unsigned int r, unsigned int g, unsigned int b)
{
    return (unsigned short)((((b & 7u) << 9) | ((g & 7u) << 5) | ((r & 7u) << 1)) & 0x0EEEu);
}

static GR__UNUSED_FN unsigned short gr__wave3_abgr_to_saturn1555(gr_unum pixel)
{
    unsigned long r = (unsigned long)(pixel & 0xFFu);
    unsigned long g = (unsigned long)((pixel >> 8) & 0xFFu);
    unsigned long b = (unsigned long)((pixel >> 16) & 0xFFu);
    return (unsigned short)(0x8000u |
                            ((b >> 3) << 10) |
                            ((g >> 3) << 5) |
                            (r >> 3));
}

static GR__UNUSED_FN void gr__wave3_build_snes_palette(unsigned short *palette)
{
    int i;
    if (!palette) return;
    for (i = 0; i < 256; ++i) {
        unsigned long r = (unsigned long)(((i >> 5) & 0x07) * 255 / 7);
        unsigned long g = (unsigned long)(((i >> 2) & 0x07) * 255 / 7);
        unsigned long b = (unsigned long)((i & 0x03) * 255 / 3);
        palette[i] = gr__wave3_rgb_to_bgr555(r, g, b);
    }
}

static GR__UNUSED_FN void gr__wave3_build_md_palette(unsigned short *palette)
{
    int i;
    if (!palette) return;
    for (i = 0; i < 16; ++i) {
        unsigned int r = 0;
        unsigned int g = 0;
        unsigned int b = 0;
        unsigned int level_on = (i & 8) ? 7u : 4u;
        unsigned int level_off = (i & 8) ? 2u : 0u;
        if (i & 4) r = level_on;
        else if (i == 8) r = level_off;
        if (i & 2) g = level_on;
        else if (i == 8) g = level_off;
        if (i & 1) b = level_on;
        else if (i == 8) b = level_off;
        palette[i] = gr__wave3_md_rgb333(r, g, b);
    }
}

static GR__UNUSED_FN void gr__wave3_scale_to_index332(unsigned char *dst,
                                        int dst_w,
                                        int dst_h,
                                        const gr_unum *src,
                                        int src_w,
                                        int src_h,
                                        int src_stride_pixels)
{
    int x;
    int y;
    if (!dst || !src || dst_w <= 0 || dst_h <= 0 || src_w <= 0 || src_h <= 0)
        return;

    for (y = 0; y < dst_h; ++y) {
        int sy = (y * src_h) / dst_h;
        const gr_unum *src_row = src + (long)sy * (long)src_stride_pixels;
        unsigned char *dst_row = dst + (long)y * (long)dst_w;
        for (x = 0; x < dst_w; ++x) {
            int sx = (x * src_w) / dst_w;
            dst_row[x] = gr__wave3_abgr_to_index332(src_row[sx]);
        }
    }
}

static GR__UNUSED_FN void gr__wave3_scale_to_md_index(unsigned char *dst,
                                        int dst_w,
                                        int dst_h,
                                        const gr_unum *src,
                                        int src_w,
                                        int src_h,
                                        int src_stride_pixels)
{
    int x;
    int y;
    if (!dst || !src || dst_w <= 0 || dst_h <= 0 || src_w <= 0 || src_h <= 0)
        return;

    for (y = 0; y < dst_h; ++y) {
        int sy = (y * src_h) / dst_h;
        const gr_unum *src_row = src + (long)sy * (long)src_stride_pixels;
        unsigned char *dst_row = dst + (long)y * (long)dst_w;
        for (x = 0; x < dst_w; ++x) {
            int sx = (x * src_w) / dst_w;
            dst_row[x] = (unsigned char)(gr__wave3_abgr_to_md_index(src_row[sx]) & 0x0Fu);
        }
    }
}

static GR__UNUSED_FN void gr__wave3_pack_snes_tiles(unsigned char *tile_bytes,
                                      unsigned short *tilemap,
                                      const unsigned char *indexed_frame)
{
    int tx;
    int ty;
    if (!tile_bytes || !tilemap || !indexed_frame) return;

    for (ty = 0; ty < GR__WAVE3_SNES_TILE_H; ++ty) {
        for (tx = 0; tx < GR__WAVE3_SNES_TILE_W; ++tx) {
            int tile_index = ty * GR__WAVE3_SNES_TILE_W + tx;
            unsigned char *tile = tile_bytes + (long)tile_index * GR__WAVE3_SNES_TILE_BYTES;
            int row;
            tilemap[tile_index] = (unsigned short)tile_index;
            memset(tile, 0, GR__WAVE3_SNES_TILE_BYTES);
            for (row = 0; row < 8; ++row) {
                unsigned char p0 = 0;
                unsigned char p1 = 0;
                unsigned char p2 = 0;
                unsigned char p3 = 0;
                unsigned char p4 = 0;
                unsigned char p5 = 0;
                unsigned char p6 = 0;
                unsigned char p7 = 0;
                int col;
                const unsigned char *src = indexed_frame +
                                           (long)(ty * 8 + row) * GR__WAVE3_SNES_W +
                                           (long)(tx * 8);
                for (col = 0; col < 8; ++col) {
                    unsigned char idx = src[col];
                    unsigned char bit = (unsigned char)(0x80u >> col);
                    if (idx & 0x01u) p0 |= bit;
                    if (idx & 0x02u) p1 |= bit;
                    if (idx & 0x04u) p2 |= bit;
                    if (idx & 0x08u) p3 |= bit;
                    if (idx & 0x10u) p4 |= bit;
                    if (idx & 0x20u) p5 |= bit;
                    if (idx & 0x40u) p6 |= bit;
                    if (idx & 0x80u) p7 |= bit;
                }
                tile[row * 2 + 0] = p0;
                tile[row * 2 + 1] = p1;
                tile[16 + row * 2 + 0] = p2;
                tile[16 + row * 2 + 1] = p3;
                tile[32 + row * 2 + 0] = p4;
                tile[32 + row * 2 + 1] = p5;
                tile[48 + row * 2 + 0] = p6;
                tile[48 + row * 2 + 1] = p7;
            }
        }
    }
}

static GR__UNUSED_FN void gr__wave3_pack_md_tiles(unsigned char *tile_bytes,
                                    const unsigned char *indexed_frame)
{
    int tx;
    int ty;
    if (!tile_bytes || !indexed_frame) return;

    for (ty = 0; ty < GR__WAVE3_MD_TILE_H; ++ty) {
        for (tx = 0; tx < GR__WAVE3_MD_TILE_W; ++tx) {
            int tile_index = ty * GR__WAVE3_MD_TILE_W + tx;
            unsigned char *tile = tile_bytes + (long)tile_index * GR__WAVE3_MD_TILE_BYTES;
            int row;
            for (row = 0; row < 8; ++row) {
                const unsigned char *src = indexed_frame +
                                           (long)(ty * 8 + row) * GR__WAVE3_MD_W +
                                           (long)(tx * 8);
                int col_pair;
                for (col_pair = 0; col_pair < 4; ++col_pair) {
                    unsigned char hi = (unsigned char)(src[col_pair * 2 + 0] & 0x0Fu);
                    unsigned char lo = (unsigned char)(src[col_pair * 2 + 1] & 0x0Fu);
                    tile[row * 4 + col_pair] = (unsigned char)((hi << 4) | lo);
                }
            }
        }
    }
}

static GR__UNUSED_FN void gr__wave3_blit_scale_saturn1555(unsigned short *dst,
                                            int dst_w,
                                            int dst_h,
                                            int dst_stride_pixels,
                                            const gr_unum *src,
                                            int src_w,
                                            int src_h,
                                            int src_stride_pixels)
{
    int x;
    int y;
    if (!dst || !src || dst_w <= 0 || dst_h <= 0 || src_w <= 0 || src_h <= 0)
        return;

    for (y = 0; y < dst_h; ++y) {
        int sy = (y * src_h) / dst_h;
        unsigned short *dst_row = dst + (long)y * (long)dst_stride_pixels;
        const gr_unum *src_row = src + (long)sy * (long)src_stride_pixels;
        for (x = 0; x < dst_w; ++x) {
            int sx = (x * src_w) / dst_w;
            dst_row[x] = gr__wave3_abgr_to_saturn1555(src_row[sx]);
        }
    }
}

#ifdef __cplusplus
}
#endif

#endif /* GR_CONSOLE_NATIVE_WAVE3_PRIV_H */
