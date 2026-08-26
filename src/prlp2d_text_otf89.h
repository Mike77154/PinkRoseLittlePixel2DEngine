#ifndef PRLP2D_TEXT_OTF89_H
#define PRLP2D_TEXT_OTF89_H

#include "otf_c89.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef PRLP2DOTF89_MAX_GLYPHS
#define PRLP2DOTF89_MAX_GLYPHS 160
#endif
#ifndef PRLP2DOTF89_MAX_EDGES
#define PRLP2DOTF89_MAX_EDGES 1536
#endif
#ifndef PRLP2DOTF89_MAX_XSECTS
#define PRLP2DOTF89_MAX_XSECTS 512
#endif

typedef struct PRLP2DOTF89_Glyph_s {
    unsigned long codepoint;
    unsigned short glyph_id;
    unsigned short atlas_x;
    unsigned short atlas_y;
    unsigned short w;
    unsigned short h;
    short bearing_x;
    short bearing_top;
    short advance_px;
    unsigned char used;
} PRLP2DOTF89_Glyph;

typedef struct PRLP2DOTF89_Edge_s {
    short x0;
    short y0;
    short x1;
    short y1;
} PRLP2DOTF89_Edge;

typedef struct PRLP2DOTFRaster89_s {
    unsigned char *pixels;
    unsigned short width;
    unsigned short height;
    unsigned short stride;
    unsigned short pack_x;
    unsigned short pack_y;
    unsigned short row_h;
    int pixel_size;
    PRLP2DOTF89_Glyph glyphs[PRLP2DOTF89_MAX_GLYPHS];
    unsigned short glyph_count;
    PRLP2DOTF89_Edge edges[PRLP2DOTF89_MAX_EDGES];
    unsigned short edge_count;
    short xsects[PRLP2DOTF89_MAX_XSECTS];
} PRLP2DOTFRaster89;

void prlp2dotf89_init(PRLP2DOTFRaster89 *r, unsigned char *pixels,
                   unsigned short w, unsigned short h, unsigned short stride);
void prlp2dotf89_reset(PRLP2DOTFRaster89 *r, int pixel_size);
const PRLP2DOTF89_Glyph *prlp2dotf89_find(const PRLP2DOTFRaster89 *r, unsigned long codepoint);
int prlp2dotf89_ensure_glyph(PRLP2DOTFRaster89 *r, const otf_font *font,
                         unsigned long codepoint, const PRLP2DOTF89_Glyph **out_glyph);
int prlp2dotf89_measure_utf8(PRLP2DOTFRaster89 *r, const otf_font *font,
                         const char *text, int pixel_size,
                         int letter_spacing, int line_spacing,
                         int *out_w, int *out_h);

#ifdef __cplusplus
}
#endif

#endif
