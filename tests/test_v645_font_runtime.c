#include <stdio.h>
#include <string.h>
#include "prlp2d_text_stack89.h"

#define TW 640
#define TH 240
static unsigned long fb[TW * TH];

static int t_blit(void *user, const unsigned char *mask, int mw, int mh, int stride,
                  int dx, int dy, unsigned long argb)
{
    int x, y;
    (void)user;
    for (y = 0; y < mh; ++y) {
        int yy;
        yy = dy + y;
        if (yy < 0 || yy >= TH) continue;
        for (x = 0; x < mw; ++x) {
            int xx;
            unsigned int ma;
            unsigned int a;
            unsigned long src;
            xx = dx + x;
            if (xx < 0 || xx >= TW) continue;
            ma = mask[y * stride + x];
            if (ma == 0U) continue;
            a = (unsigned int)(((argb >> 24) & 255UL) * ma / 255U);
            src = ((unsigned long)a << 24) | (argb & 0x00FFFFFFUL);
            fb[yy * TW + xx] = src;
        }
    }
    return PRLP2DT89_PROVIDER_HANDLED;
}

static int t_fill(void *user, int x, int y, int w, int h, unsigned long argb)
{
    int xx, yy;
    (void)user;
    for (yy = y; yy < y + h; ++yy) for (xx = x; xx < x + w; ++xx)
        if (xx >= 0 && yy >= 0 && xx < TW && yy < TH) fb[yy * TW + xx] = argb;
    return PRLP2DT89_PROVIDER_HANDLED;
}

static void ppm(const char *path)
{
    FILE *f;
    int x, y;
    f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", TW, TH);
    for (y = 0; y < TH; ++y) for (x = 0; x < TW; ++x) {
        unsigned long c;
        unsigned char rgb[3];
        c = fb[y * TW + x];
        rgb[0] = (unsigned char)((c >> 16) & 255UL);
        rgb[1] = (unsigned char)((c >> 8) & 255UL);
        rgb[2] = (unsigned char)(c & 255UL);
        fwrite(rgb, 1U, 3U, f);
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    char cfg[4096];
    PRLP2DTextOutputProvider89 out;
    PRLP2DTextStats89 st;
    DroVerb89 dro;
    const char *show_args[2];
    int w, h;
    if (argc < 4) return 2;
    sprintf(cfg,
        "[Text]\n"
        "Enabled=1\n"
        "Fallback5x7=1\n"
        "DefaultFont=ttf\n"
        "DefaultStyle=body\n"
        "Font.ttf=%s\n"
        "Font.otf=%s\n"
        "Style.body.Font=ttf\n"
        "Style.body.Size=24\n"
        "Style.body.Color=#FFFFFFFF\n"
        "Style.body.Outline=1\n"
        "Style.body.OutlineColor=#FF203060\n"
        "Style.title.Font=otf\n"
        "Style.title.Size=30\n"
        "Style.title.Color=#FFFFD080\n"
        "Style.title.ShadowX=2\n"
        "Style.title.ShadowY=2\n"
        "Style.title.ShadowColor=#A0000000\n"
        "Style.wrap.Font=ttf\n"
        "Style.wrap.Size=18\n"
        "Style.wrap.Wrap=1\n"
        "Style.wrap.Width=300\n"
        "Style.wrap.Align=center\n",
        argv[1], argv[2]);
    memset(fb, 0, sizeof(fb));
    if (!prlp2d_text89_init(".", cfg)) return 3;
    memset(&out, 0, sizeof(out)); out.blit_alpha = t_blit; out.fill_rect = t_fill;
    prlp2d_text89_set_output_provider(&out);
    if (!prlp2d_text89_draw_style("TTF atlas: AaBb 0123", 18, 58, 600, 40, "body")) return 4;
    if (!prlp2d_text89_draw_style("OTF CFF: Vector Type", 18, 100, 600, 45, "title")) return 5;
    if (!prlp2d_text89_draw_style("Multiple font aliases with word wrapping, alignment, outline and shadow.", 18, 150, 300, 80, "wrap")) return 6;
    if (!prlp2d_text89_measure_style("OTF CFF", "title", 0, &w, &h)) return 7;
    dro89_init(&dro);
    if (!prlp2d_text89_register_droverb(&dro, 40)) return 8;
    show_args[0] = "text@body:proof";
    show_args[1] = "DroVerb_style_show";
    if (dro89_execute(&dro, "show", 2, show_args) != DRO89_PROVIDER_HANDLED) return 9;
    prlp2d_text89_render_displayables();
    prlp2d_text89_get_stats(&st);
    printf("V645 FONT PASS active=%s format=%s fonts=%u styles=%u loads=%lu switches=%lu fontdraw=%lu fallback=%lu otf=%lu measure=%dx%d\n",
           prlp2d_text89_active_font_name(), prlp2d_text89_active_format_name(),
           (unsigned)prlp2d_text89_state()->font_count, (unsigned)prlp2d_text89_state()->style_count,
           st.font_loads, st.font_switches, st.font_draw_calls, st.fallback_draw_calls,
           st.otf_glyph_rasters, w, h);
    if (st.font_draw_calls == 0UL || st.otf_glyph_rasters == 0UL || st.show_calls == 0UL) return 10;
    ppm(argv[3]);
    return 0;
}
