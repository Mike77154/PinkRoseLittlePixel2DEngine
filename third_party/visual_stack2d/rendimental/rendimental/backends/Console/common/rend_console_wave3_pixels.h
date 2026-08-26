#ifndef REND_CONSOLE_WAVE3_PIXELS_H
#define REND_CONSOLE_WAVE3_PIXELS_H

#include "rend_console_wave2_pixels.h"
#include <string.h>

#ifndef REN__UNUSED_FN
#  if defined(__GNUC__) || defined(__clang__)
#    define REN__UNUSED_FN __attribute__((unused))
#  else
#    define REN__UNUSED_FN
#  endif
#endif

#define REN__WAVE3_SNES_W 256
#define REN__WAVE3_SNES_H 224
#define REN__WAVE3_SNES_TILE_W 32
#define REN__WAVE3_SNES_TILE_H 28
#define REN__WAVE3_SNES_TILE_COUNT (REN__WAVE3_SNES_TILE_W * REN__WAVE3_SNES_TILE_H)
#define REN__WAVE3_SNES_TILE_BYTES 64
#define REN__WAVE3_SNES_MAP_BYTES (REN__WAVE3_SNES_TILE_COUNT * 2)
#define REN__WAVE3_SNES_GFX_BYTES (REN__WAVE3_SNES_TILE_COUNT * REN__WAVE3_SNES_TILE_BYTES)

#define REN__WAVE3_MD_W 320
#define REN__WAVE3_MD_H 224
#define REN__WAVE3_MD_TILE_W 40
#define REN__WAVE3_MD_TILE_H 28
#define REN__WAVE3_MD_TILE_COUNT (REN__WAVE3_MD_TILE_W * REN__WAVE3_MD_TILE_H)
#define REN__WAVE3_MD_TILE_BYTES 32
#define REN__WAVE3_MD_GFX_BYTES (REN__WAVE3_MD_TILE_COUNT * REN__WAVE3_MD_TILE_BYTES)

#define REN__WAVE3_SATURN_W 320
#define REN__WAVE3_SATURN_H 240
#define REN__WAVE3_SATURN_STRIDE 512

static REN__UNUSED_FN unsigned short ren__wave3_rgb_to_bgr555(unsigned long r, unsigned long g, unsigned long b)
{
    return (unsigned short)(((b >> 3) << 10) |
                            ((g >> 3) << 5) |
                            (r >> 3));
}

static REN__UNUSED_FN unsigned char ren__wave3_bgra_to_index332(const unsigned char *px)
{
    unsigned long b = (unsigned long)px[0];
    unsigned long g = (unsigned long)px[1];
    unsigned long r = (unsigned long)px[2];
    return (unsigned char)((((unsigned char)(r >> 5)) << 5) |
                           (((unsigned char)(g >> 5)) << 2) |
                           ((unsigned char)(b >> 6)));
}

static REN__UNUSED_FN unsigned char ren__wave3_bgra_to_md_index(const unsigned char *px)
{
    unsigned long b = (unsigned long)px[0];
    unsigned long g = (unsigned long)px[1];
    unsigned long r = (unsigned long)px[2];
    unsigned long luminance = (r * 3u) + (g * 4u) + b;
    unsigned char idx = 0;
    if (luminance >= 1024u) idx |= 8u;
    if (r >= 96u) idx |= 4u;
    if (g >= 96u) idx |= 2u;
    if (b >= 96u) idx |= 1u;
    return idx;
}

static REN__UNUSED_FN unsigned short ren__wave3_md_rgb333(unsigned int r, unsigned int g, unsigned int b)
{
    return (unsigned short)((((b & 7u) << 9) | ((g & 7u) << 5) | ((r & 7u) << 1)) & 0x0EEEu);
}

static REN__UNUSED_FN unsigned short ren__wave3_bgra_to_saturn1555(const unsigned char *px)
{
    unsigned long b = (unsigned long)px[0];
    unsigned long g = (unsigned long)px[1];
    unsigned long r = (unsigned long)px[2];
    return (unsigned short)(0x8000u |
                            ((b >> 3) << 10) |
                            ((g >> 3) << 5) |
                            (r >> 3));
}

static REN__UNUSED_FN void ren__wave3_build_snes_palette(unsigned short *palette)
{
    int i;
    if (!palette) return;
    for (i = 0; i < 256; ++i) {
        unsigned long r = (unsigned long)(((i >> 5) & 0x07) * 255 / 7);
        unsigned long g = (unsigned long)(((i >> 2) & 0x07) * 255 / 7);
        unsigned long b = (unsigned long)((i & 0x03) * 255 / 3);
        palette[i] = ren__wave3_rgb_to_bgr555(r, g, b);
    }
}

static REN__UNUSED_FN void ren__wave3_build_md_palette(unsigned short *palette)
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
        palette[i] = ren__wave3_md_rgb333(r, g, b);
    }
}

static REN__UNUSED_FN void ren__wave3_scale_to_index332(unsigned char *dst,
                                         int dst_w,
                                         int dst_h,
                                         const Ren_SoftFB_View *view)
{
    int x;
    int y;
    if (!dst || !view || !view->pixels_bgra || dst_w <= 0 || dst_h <= 0 ||
        view->width <= 0 || view->height <= 0 || view->stride_bytes <= 0)
        return;

    for (y = 0; y < dst_h; ++y) {
        int sy = (y * view->height) / dst_h;
        const unsigned char *src_row = (const unsigned char*)view->pixels_bgra + (long)sy * (long)view->stride_bytes;
        unsigned char *dst_row = dst + (long)y * (long)dst_w;
        for (x = 0; x < dst_w; ++x) {
            int sx = (x * view->width) / dst_w;
            const unsigned char *px = src_row + (long)sx * 4L;
            dst_row[x] = ren__wave3_bgra_to_index332(px);
        }
    }
}

static REN__UNUSED_FN void ren__wave3_scale_to_md_index(unsigned char *dst,
                                         int dst_w,
                                         int dst_h,
                                         const Ren_SoftFB_View *view)
{
    int x;
    int y;
    if (!dst || !view || !view->pixels_bgra || dst_w <= 0 || dst_h <= 0 ||
        view->width <= 0 || view->height <= 0 || view->stride_bytes <= 0)
        return;

    for (y = 0; y < dst_h; ++y) {
        int sy = (y * view->height) / dst_h;
        const unsigned char *src_row = (const unsigned char*)view->pixels_bgra + (long)sy * (long)view->stride_bytes;
        unsigned char *dst_row = dst + (long)y * (long)dst_w;
        for (x = 0; x < dst_w; ++x) {
            int sx = (x * view->width) / dst_w;
            const unsigned char *px = src_row + (long)sx * 4L;
            dst_row[x] = (unsigned char)(ren__wave3_bgra_to_md_index(px) & 0x0Fu);
        }
    }
}

static REN__UNUSED_FN void ren__wave3_pack_snes_tiles(unsigned char *tile_bytes,
                                       unsigned short *tilemap,
                                       const unsigned char *indexed_frame)
{
    int tx;
    int ty;
    if (!tile_bytes || !tilemap || !indexed_frame) return;
    for (ty = 0; ty < REN__WAVE3_SNES_TILE_H; ++ty) {
        for (tx = 0; tx < REN__WAVE3_SNES_TILE_W; ++tx) {
            int tile_index = ty * REN__WAVE3_SNES_TILE_W + tx;
            unsigned char *tile = tile_bytes + (long)tile_index * REN__WAVE3_SNES_TILE_BYTES;
            int row;
            tilemap[tile_index] = (unsigned short)tile_index;
            memset(tile, 0, REN__WAVE3_SNES_TILE_BYTES);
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
                                           (long)(ty * 8 + row) * REN__WAVE3_SNES_W +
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

static REN__UNUSED_FN void ren__wave3_pack_md_tiles(unsigned char *tile_bytes,
                                     const unsigned char *indexed_frame)
{
    int tx;
    int ty;
    if (!tile_bytes || !indexed_frame) return;
    for (ty = 0; ty < REN__WAVE3_MD_TILE_H; ++ty) {
        for (tx = 0; tx < REN__WAVE3_MD_TILE_W; ++tx) {
            int tile_index = ty * REN__WAVE3_MD_TILE_W + tx;
            unsigned char *tile = tile_bytes + (long)tile_index * REN__WAVE3_MD_TILE_BYTES;
            int row;
            for (row = 0; row < 8; ++row) {
                const unsigned char *src = indexed_frame +
                                           (long)(ty * 8 + row) * REN__WAVE3_MD_W +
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

static REN__UNUSED_FN void ren__wave3_blit_view_saturn1555(unsigned short *dst,
                                            int dst_w,
                                            int dst_h,
                                            int dst_stride_pixels,
                                            const Ren_SoftFB_View *view)
{
    int x;
    int y;
    if (!dst || !view || !view->pixels_bgra || dst_w <= 0 || dst_h <= 0 ||
        view->width <= 0 || view->height <= 0 || view->stride_bytes <= 0)
        return;

    for (y = 0; y < dst_h; ++y) {
        int sy = (y * view->height) / dst_h;
        const unsigned char *src_row = (const unsigned char*)view->pixels_bgra + (long)sy * (long)view->stride_bytes;
        unsigned short *dst_row = dst + (long)y * (long)dst_stride_pixels;
        for (x = 0; x < dst_w; ++x) {
            int sx = (x * view->width) / dst_w;
            const unsigned char *px = src_row + (long)sx * 4L;
            dst_row[x] = ren__wave3_bgra_to_saturn1555(px);
        }
    }
}

#endif /* REND_CONSOLE_WAVE3_PIXELS_H */
