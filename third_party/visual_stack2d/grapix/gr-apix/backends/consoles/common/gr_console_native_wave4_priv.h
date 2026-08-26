#ifndef GR_CONSOLE_NATIVE_WAVE4_PRIV_H
#define GR_CONSOLE_NATIVE_WAVE4_PRIV_H

#include "gr_console_native_wave4.h"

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

#define GR__WAVE4_GBA_W 240
#define GR__WAVE4_GBA_H 160

#define GR__WAVE4_NDS_W 256
#define GR__WAVE4_NDS_H 192
#define GR__WAVE4_NDS_BG_W 256
#define GR__WAVE4_NDS_BG_H 256

#define GR__WAVE4_GB_W 160
#define GR__WAVE4_GB_H 144
#define GR__WAVE4_GB_MAP_W 20
#define GR__WAVE4_GB_MAP_H 18
#define GR__WAVE4_GB_MAP_BYTES (GR__WAVE4_GB_MAP_W * GR__WAVE4_GB_MAP_H)

#define GR__WAVE4_NES_W 256
#define GR__WAVE4_NES_H 240
#define GR__WAVE4_NES_MAP_W 32
#define GR__WAVE4_NES_MAP_H 30
#define GR__WAVE4_NES_MAP_BYTES (GR__WAVE4_NES_MAP_W * GR__WAVE4_NES_MAP_H)

#define GR__WAVE4_GBDK_MAX_TILES 256
#define GR__WAVE4_GBDK_TILE_BYTES 16
#define GR__WAVE4_GBDK_CHR_BYTES (GR__WAVE4_GBDK_MAX_TILES * GR__WAVE4_GBDK_TILE_BYTES)

static GR__UNUSED_FN unsigned short gr__wave4_abgr_to_bgr555_opaque(gr_unum pixel)
{
    unsigned long r = (unsigned long)(pixel & 0xFFu);
    unsigned long g = (unsigned long)((pixel >> 8) & 0xFFu);
    unsigned long b = (unsigned long)((pixel >> 16) & 0xFFu);
    return (unsigned short)(0x8000u | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3));
}

static GR__UNUSED_FN void gr__wave4_blit_rgb555_opaque(unsigned short *dst,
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
            dst_row[x] = gr__wave4_abgr_to_bgr555_opaque(src_row[sx]);
        }
    }
}

static GR__UNUSED_FN unsigned char gr__wave4_abgr_to_gray2(gr_unum pixel)
{
    unsigned long r = (unsigned long)(pixel & 0xFFu);
    unsigned long g = (unsigned long)((pixel >> 8) & 0xFFu);
    unsigned long b = (unsigned long)((pixel >> 16) & 0xFFu);
    unsigned long lum = (r * 30u) + (g * 59u) + (b * 11u);
    lum /= 100u;
    if (lum >= 192u) return 0u;
    if (lum >= 128u) return 1u;
    if (lum >= 64u) return 2u;
    return 3u;
}

static GR__UNUSED_FN int gr__wave4_pack_gbdk_tiles_from_abgr(unsigned char *chr_bytes,
                                               int max_tiles,
                                               unsigned char *tilemap,
                                               int map_w,
                                               int map_h,
                                               const gr_unum *src,
                                               int src_w,
                                               int src_h,
                                               int src_stride_pixels,
                                               int *out_unique_tiles)
{
    int tx;
    int ty;
    int unique_tiles;
    unsigned char tile[GR__WAVE4_GBDK_TILE_BYTES];

    if (!chr_bytes || !tilemap || !src || map_w <= 0 || map_h <= 0 ||
        src_w <= 0 || src_h <= 0 || max_tiles <= 0)
        return 0;

    memset(chr_bytes, 0, (size_t)max_tiles * GR__WAVE4_GBDK_TILE_BYTES);
    unique_tiles = 1; /* reserve tile 0 as blank/fallback */

    for (ty = 0; ty < map_h; ++ty) {
        for (tx = 0; tx < map_w; ++tx) {
            int row;
            int found = -1;
            memset(tile, 0, sizeof(tile));
            for (row = 0; row < 8; ++row) {
                unsigned char plane0 = 0u;
                unsigned char plane1 = 0u;
                int sy = ((ty * 8 + row) * src_h) / (map_h * 8);
                const gr_unum *src_row = src + (long)sy * (long)src_stride_pixels;
                int col;
                for (col = 0; col < 8; ++col) {
                    int sx = ((tx * 8 + col) * src_w) / (map_w * 8);
                    unsigned char idx = gr__wave4_abgr_to_gray2(src_row[sx]);
                    unsigned char bit = (unsigned char)(0x80u >> col);
                    if (idx & 1u) plane0 |= bit;
                    if (idx & 2u) plane1 |= bit;
                }
                tile[row] = plane0;
                tile[row + 8] = plane1;
            }

            {
                int probe;
                for (probe = 0; probe < unique_tiles; ++probe) {
                    if (memcmp(chr_bytes + (long)probe * GR__WAVE4_GBDK_TILE_BYTES,
                               tile,
                               GR__WAVE4_GBDK_TILE_BYTES) == 0) {
                        found = probe;
                        break;
                    }
                }
            }

            if (found < 0) {
                if (unique_tiles < max_tiles) {
                    memcpy(chr_bytes + (long)unique_tiles * GR__WAVE4_GBDK_TILE_BYTES,
                           tile,
                           GR__WAVE4_GBDK_TILE_BYTES);
                    found = unique_tiles;
                    unique_tiles++;
                } else {
                    found = 0;
                }
            }

            tilemap[ty * map_w + tx] = (unsigned char)found;
        }
    }

    if (out_unique_tiles) *out_unique_tiles = unique_tiles;
    return 1;
}

#ifdef __cplusplus
}
#endif

#endif /* GR_CONSOLE_NATIVE_WAVE4_PRIV_H */
