#ifndef PRLP2D_TEXT_STACK89_H
#define PRLP2D_TEXT_STACK89_H

#include "monika_fontcore.h"
#include "droverb89.h"
#include "prlp2d_text_otf89.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PRLP2DT89_VERSION_MAJOR 0
#define PRLP2DT89_VERSION_MINOR 2
#define PRLP2DT89_VERSION_PATCH 0

#ifndef PRLP2DT89_PATH_CAP
#define PRLP2DT89_PATH_CAP 320
#endif
#ifndef PRLP2DT89_FONT_BYTES_CAP
#define PRLP2DT89_FONT_BYTES_CAP 2097152UL
#endif
#ifndef PRLP2DT89_SFNT_BYTES_CAP
#define PRLP2DT89_SFNT_BYTES_CAP 2097152UL
#endif
#ifndef PRLP2DT89_WORK_BYTES_CAP
#define PRLP2DT89_WORK_BYTES_CAP 2097152UL
#endif
#define PRLP2DT89_ATLAS_W 512
#define PRLP2DT89_ATLAS_H 512
#define PRLP2DT89_MAX_GLYPHS 160
#define PRLP2DT89_MAX_POINTS 4096
#define PRLP2DT89_MAX_CONTOURS 512
#define PRLP2DT89_MAX_LAYOUT 512
#define PRLP2DT89_MAX_QUADS 512
#define PRLP2DT89_DISPLAYABLES 32
#define PRLP2DT89_TEXT_CAP 512
#define PRLP2DT89_TAG_CAP 48
#define PRLP2DT89_FONT_SLOTS 16
#define PRLP2DT89_STYLE_SLOTS 16
#define PRLP2DT89_NAME_CAP 48
#define PRLP2DT89_WRAP_CAP 4096

#define PRLP2DT89_PROVIDER_ERROR   (-1)
#define PRLP2DT89_PROVIDER_DECLINE 0
#define PRLP2DT89_PROVIDER_HANDLED 1

#define PRLP2DT89_ALIGN_LEFT   0
#define PRLP2DT89_ALIGN_CENTER 1
#define PRLP2DT89_ALIGN_RIGHT  2
#define PRLP2DT89_VALIGN_TOP    0
#define PRLP2DT89_VALIGN_MIDDLE 1
#define PRLP2DT89_VALIGN_BOTTOM 2

typedef int (*prlp2dt89_blit_alpha_fn)(void *user,
                                    const unsigned char *mask,
                                    int mask_w, int mask_h, int mask_stride,
                                    int dst_x, int dst_y,
                                    unsigned long argb);
typedef int (*prlp2dt89_fill_rect_fn)(void *user,
                                  int x, int y, int w, int h,
                                  unsigned long argb);

typedef struct PRLP2DTextOutputProvider89_s {
    prlp2dt89_blit_alpha_fn blit_alpha;
    prlp2dt89_fill_rect_fn fill_rect;
    void *user;
} PRLP2DTextOutputProvider89;

typedef struct PRLP2DTextFontDef89_s {
    char alias[PRLP2DT89_NAME_CAP];
    char path[PRLP2DT89_PATH_CAP];
    unsigned char used;
} PRLP2DTextFontDef89;

typedef struct PRLP2DTextStyle89_s {
    char name[PRLP2DT89_NAME_CAP];
    char font[PRLP2DT89_NAME_CAP];
    int pixel_size;
    unsigned long color;
    int align;
    int valign;
    int wrap;
    int max_width;
    int line_spacing;
    int letter_spacing;
    int outline_px;
    unsigned long outline_color;
    int shadow_x;
    int shadow_y;
    unsigned long shadow_color;
    unsigned char used;
} PRLP2DTextStyle89;

typedef struct PRLP2DTextDisplayable89_s {
    char tag[PRLP2DT89_TAG_CAP];
    char text[PRLP2DT89_TEXT_CAP];
    char style[PRLP2DT89_NAME_CAP];
    int x;
    int y;
    int w;
    int h;
    int pixel_size;
    unsigned long color;
    unsigned char visible;
    unsigned char used;
} PRLP2DTextDisplayable89;

typedef struct PRLP2DTextStats89_s {
    unsigned long draw_calls;
    unsigned long font_draw_calls;
    unsigned long fallback_draw_calls;
    unsigned long glyph_blits;
    unsigned long show_calls;
    unsigned long font_loads;
    unsigned long font_switches;
    unsigned long otf_glyph_rasters;
    unsigned long wrapped_lines;
} PRLP2DTextStats89;

typedef struct PRLP2DTextStack89_s {
    MFC_Font font;
    MFC_Scratch scratch;
    GWT_Outline outline;
    GWT_Atlas atlas;
    GWT_AtlasGlyph atlas_glyphs[PRLP2DT89_MAX_GLYPHS];
    GWT_Point outline_points[PRLP2DT89_MAX_POINTS];
    GWT_Contour outline_contours[PRLP2DT89_MAX_CONTOURS];
    GWT_LayoutGlyph layout[PRLP2DT89_MAX_LAYOUT];
    GWT_TextQuad quads[PRLP2DT89_MAX_QUADS];
    PRLP2DOTFRaster89 otf_raster;
    unsigned char font_bytes[PRLP2DT89_FONT_BYTES_CAP];
    unsigned char sfnt_bytes[PRLP2DT89_SFNT_BYTES_CAP];
    unsigned char work_bytes[PRLP2DT89_WORK_BYTES_CAP];
    unsigned char atlas_pixels[PRLP2DT89_ATLAS_W * PRLP2DT89_ATLAS_H];
    unsigned long font_byte_count;
    PRLP2DTextFontDef89 fonts[PRLP2DT89_FONT_SLOTS];
    PRLP2DTextStyle89 styles[PRLP2DT89_STYLE_SLOTS];
    unsigned short font_count;
    unsigned short style_count;
    PRLP2DTextDisplayable89 displayables[PRLP2DT89_DISPLAYABLES];
    PRLP2DTextOutputProvider89 output;
    char root[PRLP2DT89_PATH_CAP];
    char font_path[PRLP2DT89_PATH_CAP];
    char default_font[PRLP2DT89_NAME_CAP];
    char active_font[PRLP2DT89_NAME_CAP];
    char default_style[PRLP2DT89_NAME_CAP];
    int enabled;
    int fallback_enabled;
    int default_pixel_size;
    unsigned char samples_log2;
    int font_loaded;
    int raster_ready;
    int raster_kind;
    int ready;
    int last_error;
    PRLP2DTextStats89 stats;
} PRLP2DTextStack89;

int prlp2d_text89_init(const char *game_root, const char *config_text);
void prlp2d_text89_shutdown(void);
int prlp2d_text89_ready(void);
PRLP2DTextStack89 *prlp2d_text89_state(void);
void prlp2d_text89_set_output_provider(const PRLP2DTextOutputProvider89 *provider);
int prlp2d_text89_load_config_text(const char *config_text);
int prlp2d_text89_define_font(const char *alias, const char *path);
int prlp2d_text89_select_font(const char *alias);
int prlp2d_text89_load_font_file(const char *path);
int prlp2d_text89_font_supported(const char *alias);
const char *prlp2d_text89_active_font_name(void);
const char *prlp2d_text89_active_format_name(void);
int prlp2d_text89_define_style(const PRLP2DTextStyle89 *style);
const PRLP2DTextStyle89 *prlp2d_text89_find_style(const char *name);
int prlp2d_text89_draw(const char *text, int x, int y, int pixel_size, unsigned long argb);
int prlp2d_text89_draw_style(const char *text, int x, int y, int w, int h, const char *style_name);
int prlp2d_text89_measure(const char *text, int pixel_size, int *out_w, int *out_h);
int prlp2d_text89_measure_style(const char *text, const char *style_name, int max_width, int *out_w, int *out_h);
int prlp2d_text89_show(const char *tag, const char *text, int x, int y, int pixel_size, unsigned long argb);
int prlp2d_text89_show_style(const char *tag, const char *text, int x, int y, int w, int h, const char *style_name);
int prlp2d_text89_hide(const char *tag);
void prlp2d_text89_render_displayables(void);
int prlp2d_text89_register_droverb(DroVerb89 *droverbs, int priority);
void prlp2d_text89_get_stats(PRLP2DTextStats89 *out_stats);

#ifdef __cplusplus
}
#endif
#endif
