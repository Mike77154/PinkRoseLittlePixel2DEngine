#include "prlp2d_text_stack89.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

static PRLP2DTextStack89 prlp2dt89;

static void prlp2dt89_copy(char *dst, unsigned int cap, const char *src)
{
    unsigned int i;
    if (!dst || cap == 0U) return;
    if (!src) { dst[0] = '\0'; return; }
    i = 0U;
    while (src[i] && i + 1U < cap) { dst[i] = src[i]; ++i; }
    dst[i] = '\0';
}

static int prlp2dt89_ieq(const char *a, const char *b)
{
    unsigned char ca;
    unsigned char cb;
    if (!a || !b) return 0;
    while (*a && *b) {
        ca = (unsigned char)tolower((unsigned char)*a++);
        cb = (unsigned char)tolower((unsigned char)*b++);
        if (ca != cb) return 0;
    }
    return *a == '\0' && *b == '\0';
}

static void prlp2dt89_trim(char *s)
{
    unsigned int i;
    unsigned int j;
    unsigned int n;
    if (!s) return;
    n = (unsigned int)strlen(s);
    while (n > 0U && isspace((unsigned char)s[n - 1U])) s[--n] = '\0';
    i = 0U;
    while (s[i] && isspace((unsigned char)s[i])) ++i;
    if (i > 0U) {
        j = 0U;
        while (s[i]) s[j++] = s[i++];
        s[j] = '\0';
    }
}

static int prlp2dt89_join(char *dst, unsigned int cap, const char *a, const char *b, const char *c)
{
    const char *p[3];
    unsigned int pi;
    unsigned int i;
    unsigned int n;
    if (!dst || cap == 0U) return 0;
    p[0] = a ? a : ""; p[1] = b ? b : ""; p[2] = c ? c : "";
    n = 0U;
    for (pi = 0U; pi < 3U; ++pi) {
        i = 0U;
        while (p[pi][i]) {
            if (n + 1U >= cap) { dst[0] = '\0'; return 0; }
            dst[n++] = p[pi][i++];
        }
    }
    dst[n] = '\0';
    return 1;
}

static unsigned long prlp2dt89_read_file(const char *path, unsigned char *dst, unsigned long cap)
{
    FILE *f;
    unsigned long total;
    size_t got;
    if (!path || !dst || cap == 0UL) return 0UL;
    f = fopen(path, "rb");
    if (!f) return 0UL;
    total = 0UL;
    while (total < cap) {
        unsigned long remain;
        remain = cap - total;
        got = fread(dst + total, 1U, remain > 65536UL ? 65536U : (size_t)remain, f);
        if (got == 0U) break;
        total += (unsigned long)got;
    }
    if (!feof(f)) { fclose(f); return 0UL; }
    fclose(f);
    return total;
}

static const char *prlp2dt89_font5x7(char ch, int row)
{
    static const char *blank[7] = {".....",".....",".....",".....",".....",".....","....."};
    static const char *unk[7]   = {"#####","....#","...#.","..#..",".....","..#..","....."};
    static const char *A[7] = {".###.","#...#","#...#","#####","#...#","#...#","#...#"};
    static const char *B[7] = {"####.","#...#","#...#","####.","#...#","#...#","####."};
    static const char *C[7] = {".####","#....","#....","#....","#....","#....",".####"};
    static const char *D[7] = {"####.","#...#","#...#","#...#","#...#","#...#","####."};
    static const char *E[7] = {"#####","#....","#....","####.","#....","#....","#####"};
    static const char *F[7] = {"#####","#....","#....","####.","#....","#....","#...."};
    static const char *G[7] = {".####","#....","#....","#.###","#...#","#...#",".###."};
    static const char *H[7] = {"#...#","#...#","#...#","#####","#...#","#...#","#...#"};
    static const char *I[7] = {"#####","..#..","..#..","..#..","..#..","..#..","#####"};
    static const char *J[7] = {"..###","...#.","...#.","...#.","#..#.","#..#.",".##.."};
    static const char *K[7] = {"#...#","#..#.","#.#..","##...","#.#..","#..#.","#...#"};
    static const char *L[7] = {"#....","#....","#....","#....","#....","#....","#####"};
    static const char *M[7] = {"#...#","##.##","#.#.#","#...#","#...#","#...#","#...#"};
    static const char *N[7] = {"#...#","##..#","#.#.#","#..##","#...#","#...#","#...#"};
    static const char *O[7] = {".###.","#...#","#...#","#...#","#...#","#...#",".###."};
    static const char *P[7] = {"####.","#...#","#...#","####.","#....","#....","#...."};
    static const char *Q[7] = {".###.","#...#","#...#","#...#","#.#.#","#..#.",".##.#"};
    static const char *R[7] = {"####.","#...#","#...#","####.","#.#..","#..#.","#...#"};
    static const char *S[7] = {".####","#....","#....",".###.","....#","....#","####."};
    static const char *T[7] = {"#####","..#..","..#..","..#..","..#..","..#..","..#.."};
    static const char *U[7] = {"#...#","#...#","#...#","#...#","#...#","#...#",".###."};
    static const char *V[7] = {"#...#","#...#","#...#","#...#","#...#",".#.#.","..#.."};
    static const char *W[7] = {"#...#","#...#","#...#","#.#.#","#.#.#","##.##","#...#"};
    static const char *X[7] = {"#...#","#...#",".#.#.","..#..",".#.#.","#...#","#...#"};
    static const char *Y[7] = {"#...#","#...#",".#.#.","..#..","..#..","..#..","..#.."};
    static const char *Z[7] = {"#####","....#","...#.","..#..",".#...","#....","#####"};
    static const char *n0[7] = {".###.","#...#","#..##","#.#.#","##..#","#...#",".###."};
    static const char *n1[7] = {"..#..",".##..","..#..","..#..","..#..","..#..",".###."};
    static const char *n2[7] = {".###.","#...#","....#","...#.","..#..",".#...","#####"};
    static const char *n3[7] = {"####.","....#","....#",".###.","....#","....#","####."};
    static const char *n4[7] = {"#...#","#...#","#...#","#####","....#","....#","....#"};
    static const char *n5[7] = {"#####","#....","#....","####.","....#","....#","####."};
    static const char *n6[7] = {".####","#....","#....","####.","#...#","#...#",".###."};
    static const char *n7[7] = {"#####","....#","...#.","..#..",".#...",".#...",".#..."};
    static const char *n8[7] = {".###.","#...#","#...#",".###.","#...#","#...#",".###."};
    static const char *n9[7] = {".###.","#...#","#...#",".####","....#","....#","####."};
    static const char *colon[7] = {".....","..#..","..#..",".....","..#..","..#..","....."};
    static const char *dot[7] = {".....",".....",".....",".....",".....","..#..","..#.."};
    static const char *dash[7] = {".....",".....",".....","#####",".....",".....","....."};
    static const char *slash[7] = {"....#","...#.","...#.","..#..",".#...",".#...","#...."};
    if (row < 0 || row >= 7) return blank[0];
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    switch (ch) {
        case ' ': return blank[row]; case 'A': return A[row]; case 'B': return B[row]; case 'C': return C[row];
        case 'D': return D[row]; case 'E': return E[row]; case 'F': return F[row]; case 'G': return G[row];
        case 'H': return H[row]; case 'I': return I[row]; case 'J': return J[row]; case 'K': return K[row];
        case 'L': return L[row]; case 'M': return M[row]; case 'N': return N[row]; case 'O': return O[row];
        case 'P': return P[row]; case 'Q': return Q[row]; case 'R': return R[row]; case 'S': return S[row];
        case 'T': return T[row]; case 'U': return U[row]; case 'V': return V[row]; case 'W': return W[row];
        case 'X': return X[row]; case 'Y': return Y[row]; case 'Z': return Z[row];
        case '0': return n0[row]; case '1': return n1[row]; case '2': return n2[row]; case '3': return n3[row];
        case '4': return n4[row]; case '5': return n5[row]; case '6': return n6[row]; case '7': return n7[row];
        case '8': return n8[row]; case '9': return n9[row]; case ':': return colon[row]; case '.': return dot[row];
        case '-': return dash[row]; case '/': return slash[row]; default: return unk[row];
    }
}

static unsigned long prlp2dt89_parse_color(const char *s, unsigned long fallback)
{
    unsigned long v;
    unsigned int digits;
    const char *p;
    if (!s || !s[0]) return fallback;
    p = s;
    if (*p == '#') ++p;
    v = 0UL; digits = 0U;
    while (*p) {
        unsigned int n;
        unsigned char c;
        c = (unsigned char)*p++;
        if (c >= '0' && c <= '9') n = (unsigned int)(c - '0');
        else if (c >= 'a' && c <= 'f') n = 10U + (unsigned int)(c - 'a');
        else if (c >= 'A' && c <= 'F') n = 10U + (unsigned int)(c - 'A');
        else break;
        if (digits >= 8U) return fallback;
        v = (v << 4) | (unsigned long)n;
        ++digits;
    }
    if (digits == 6U) return 0xFF000000UL | v;
    if (digits == 8U) return v;
    return fallback;
}

static int prlp2dt89_parse_align(const char *s)
{
    if (prlp2dt89_ieq(s, "center") || prlp2dt89_ieq(s, "centre")) return PRLP2DT89_ALIGN_CENTER;
    if (prlp2dt89_ieq(s, "right")) return PRLP2DT89_ALIGN_RIGHT;
    return PRLP2DT89_ALIGN_LEFT;
}

static int prlp2dt89_parse_valign(const char *s)
{
    if (prlp2dt89_ieq(s, "middle") || prlp2dt89_ieq(s, "center") || prlp2dt89_ieq(s, "centre")) return PRLP2DT89_VALIGN_MIDDLE;
    if (prlp2dt89_ieq(s, "bottom")) return PRLP2DT89_VALIGN_BOTTOM;
    return PRLP2DT89_VALIGN_TOP;
}

static PRLP2DTextFontDef89 *prlp2dt89_find_font_def(const char *alias)
{
    unsigned short i;
    if (!alias) return (PRLP2DTextFontDef89 *)0;
    for (i = 0U; i < prlp2dt89.font_count; ++i) {
        if (prlp2dt89.fonts[i].used && prlp2dt89_ieq(prlp2dt89.fonts[i].alias, alias)) return &prlp2dt89.fonts[i];
    }
    return (PRLP2DTextFontDef89 *)0;
}

static PRLP2DTextStyle89 *prlp2dt89_find_style_mut(const char *name)
{
    unsigned short i;
    if (!name) return (PRLP2DTextStyle89 *)0;
    for (i = 0U; i < prlp2dt89.style_count; ++i) {
        if (prlp2dt89.styles[i].used && prlp2dt89_ieq(prlp2dt89.styles[i].name, name)) return &prlp2dt89.styles[i];
    }
    return (PRLP2DTextStyle89 *)0;
}

static void prlp2dt89_style_defaults(PRLP2DTextStyle89 *s, const char *name)
{
    if (!s) return;
    memset(s, 0, sizeof(*s));
    prlp2dt89_copy(s->name, (unsigned int)sizeof(s->name), name ? name : "default");
    s->pixel_size = prlp2dt89.default_pixel_size > 0 ? prlp2dt89.default_pixel_size : 8;
    s->color = 0xFFFFFFFFUL;
    s->align = PRLP2DT89_ALIGN_LEFT;
    s->valign = PRLP2DT89_VALIGN_TOP;
    s->wrap = 0;
    s->outline_color = 0xFF000000UL;
    s->shadow_color = 0xA0000000UL;
    s->used = 1U;
}

static PRLP2DTextStyle89 *prlp2dt89_get_or_add_style(const char *name)
{
    PRLP2DTextStyle89 *s;
    if (!name || !name[0]) return (PRLP2DTextStyle89 *)0;
    s = prlp2dt89_find_style_mut(name);
    if (s) return s;
    if (prlp2dt89.style_count >= PRLP2DT89_STYLE_SLOTS) return (PRLP2DTextStyle89 *)0;
    s = &prlp2dt89.styles[prlp2dt89.style_count++];
    prlp2dt89_style_defaults(s, name);
    return s;
}

static void prlp2dt89_defaults(void)
{
    PRLP2DTextStyle89 *s;
    memset(&prlp2dt89, 0, sizeof(prlp2dt89));
    prlp2dt89.enabled = 1;
    prlp2dt89.fallback_enabled = 1;
    prlp2dt89.default_pixel_size = 8;
    prlp2dt89.samples_log2 = 1U;
    prlp2dt89_copy(prlp2dt89.default_font, (unsigned int)sizeof(prlp2dt89.default_font), "default");
    prlp2dt89_copy(prlp2dt89.default_style, (unsigned int)sizeof(prlp2dt89.default_style), "default");
    mfc_font_clear(&prlp2dt89.font);
    mfc_scratch_init(&prlp2dt89.scratch, prlp2dt89.sfnt_bytes, PRLP2DT89_SFNT_BYTES_CAP,
                     prlp2dt89.work_bytes, PRLP2DT89_WORK_BYTES_CAP);
    prlp2dt89.outline.points = prlp2dt89.outline_points;
    prlp2dt89.outline.max_points = PRLP2DT89_MAX_POINTS;
    prlp2dt89.outline.contours = prlp2dt89.outline_contours;
    prlp2dt89.outline.max_contours = PRLP2DT89_MAX_CONTOURS;
    gwt_outline_reset(&prlp2dt89.outline);
    gwt_atlas_init(&prlp2dt89.atlas, prlp2dt89.atlas_pixels, PRLP2DT89_ATLAS_W, PRLP2DT89_ATLAS_H,
                   PRLP2DT89_ATLAS_W, prlp2dt89.atlas_glyphs, PRLP2DT89_MAX_GLYPHS);
    prlp2dotf89_init(&prlp2dt89.otf_raster, prlp2dt89.atlas_pixels, PRLP2DT89_ATLAS_W, PRLP2DT89_ATLAS_H, PRLP2DT89_ATLAS_W);
    s = prlp2dt89_get_or_add_style("default");
    if (s) prlp2dt89_copy(s->font, (unsigned int)sizeof(s->font), prlp2dt89.default_font);
}

int prlp2d_text89_define_font(const char *alias, const char *path)
{
    PRLP2DTextFontDef89 *f;
    if (!alias || !alias[0] || !path || !path[0]) return 0;
    f = prlp2dt89_find_font_def(alias);
    if (!f) {
        if (prlp2dt89.font_count >= PRLP2DT89_FONT_SLOTS) return 0;
        f = &prlp2dt89.fonts[prlp2dt89.font_count++];
        memset(f, 0, sizeof(*f));
        prlp2dt89_copy(f->alias, (unsigned int)sizeof(f->alias), alias);
        f->used = 1U;
    }
    prlp2dt89_copy(f->path, (unsigned int)sizeof(f->path), path);
    return 1;
}

int prlp2d_text89_define_style(const PRLP2DTextStyle89 *style)
{
    PRLP2DTextStyle89 *dst;
    if (!style || !style->name[0]) return 0;
    dst = prlp2dt89_get_or_add_style(style->name);
    if (!dst) return 0;
    *dst = *style;
    dst->used = 1U;
    return 1;
}

const PRLP2DTextStyle89 *prlp2d_text89_find_style(const char *name)
{
    PRLP2DTextStyle89 *s;
    s = prlp2dt89_find_style_mut(name && name[0] ? name : prlp2dt89.default_style);
    if (!s) s = prlp2dt89_find_style_mut("default");
    return s;
}

static int prlp2dt89_apply_style_key(const char *key, const char *val)
{
    const char *p;
    const char *dot;
    char name[PRLP2DT89_NAME_CAP];
    char prop[PRLP2DT89_NAME_CAP];
    unsigned int n;
    PRLP2DTextStyle89 *s;
    if (strncmp(key, "Style.", 6U) != 0 && strncmp(key, "style.", 6U) != 0) return 0;
    p = key + 6;
    dot = strchr(p, '.');
    if (!dot) return 0;
    n = (unsigned int)(dot - p);
    if (n == 0U || n >= sizeof(name)) return 0;
    memcpy(name, p, n); name[n] = '\0';
    prlp2dt89_copy(prop, (unsigned int)sizeof(prop), dot + 1);
    s = prlp2dt89_get_or_add_style(name);
    if (!s) return 0;
    if (prlp2dt89_ieq(prop, "Font")) prlp2dt89_copy(s->font, (unsigned int)sizeof(s->font), val);
    else if (prlp2dt89_ieq(prop, "Size") || prlp2dt89_ieq(prop, "PixelSize")) { int v; v = atoi(val); if (v > 0 && v <= 256) s->pixel_size = v; }
    else if (prlp2dt89_ieq(prop, "Color")) s->color = prlp2dt89_parse_color(val, s->color);
    else if (prlp2dt89_ieq(prop, "Align")) s->align = prlp2dt89_parse_align(val);
    else if (prlp2dt89_ieq(prop, "VAlign")) s->valign = prlp2dt89_parse_valign(val);
    else if (prlp2dt89_ieq(prop, "Wrap")) s->wrap = atoi(val) ? 1 : 0;
    else if (prlp2dt89_ieq(prop, "Width") || prlp2dt89_ieq(prop, "MaxWidth")) { int v; v = atoi(val); if (v >= 0) s->max_width = v; }
    else if (prlp2dt89_ieq(prop, "LineSpacing")) s->line_spacing = atoi(val);
    else if (prlp2dt89_ieq(prop, "LetterSpacing")) s->letter_spacing = atoi(val);
    else if (prlp2dt89_ieq(prop, "Outline") || prlp2dt89_ieq(prop, "OutlinePx")) { int v; v = atoi(val); if (v >= 0 && v <= 4) s->outline_px = v; }
    else if (prlp2dt89_ieq(prop, "OutlineColor")) s->outline_color = prlp2dt89_parse_color(val, s->outline_color);
    else if (prlp2dt89_ieq(prop, "ShadowX")) s->shadow_x = atoi(val);
    else if (prlp2dt89_ieq(prop, "ShadowY")) s->shadow_y = atoi(val);
    else if (prlp2dt89_ieq(prop, "ShadowColor")) s->shadow_color = prlp2dt89_parse_color(val, s->shadow_color);
    return 1;
}

int prlp2d_text89_load_config_text(const char *config_text)
{
    char buf[16384];
    char section[64];
    char *line;
    if (!config_text) return 0;
    prlp2dt89_copy(buf, (unsigned int)sizeof(buf), config_text);
    section[0] = '\0';
    line = strtok(buf, "\r\n");
    while (line) {
        char *eq;
        prlp2dt89_trim(line);
        if (line[0] == '\0' || line[0] == ';' || line[0] == '#') { line = strtok((char *)0, "\r\n"); continue; }
        if (line[0] == '[') {
            char *r;
            r = strchr(line, ']');
            if (r) { *r = '\0'; prlp2dt89_copy(section, (unsigned int)sizeof(section), line + 1); }
            line = strtok((char *)0, "\r\n");
            continue;
        }
        if (!prlp2dt89_ieq(section, "Text")) { line = strtok((char *)0, "\r\n"); continue; }
        eq = strchr(line, '=');
        if (eq) {
            char *key;
            char *val;
            *eq = '\0'; key = line; val = eq + 1;
            prlp2dt89_trim(key); prlp2dt89_trim(val);
            if (prlp2dt89_apply_style_key(key, val)) { line = strtok((char *)0, "\r\n"); continue; }
            if (strncmp(key, "Font.", 5U) == 0 || strncmp(key, "font.", 5U) == 0) {
                (void)prlp2d_text89_define_font(key + 5, val);
            } else if (prlp2dt89_ieq(key, "Enabled")) prlp2dt89.enabled = atoi(val) ? 1 : 0;
            else if (prlp2dt89_ieq(key, "Font") || prlp2dt89_ieq(key, "FontPath")) {
                prlp2dt89_copy(prlp2dt89.font_path, (unsigned int)sizeof(prlp2dt89.font_path), val);
                if (val[0]) (void)prlp2d_text89_define_font("default", val);
            }
            else if (prlp2dt89_ieq(key, "DefaultFont")) prlp2dt89_copy(prlp2dt89.default_font, (unsigned int)sizeof(prlp2dt89.default_font), val);
            else if (prlp2dt89_ieq(key, "DefaultStyle")) prlp2dt89_copy(prlp2dt89.default_style, (unsigned int)sizeof(prlp2dt89.default_style), val);
            else if (prlp2dt89_ieq(key, "PixelSize") || prlp2dt89_ieq(key, "Size")) {
                int v; v = atoi(val); if (v > 0 && v <= 256) prlp2dt89.default_pixel_size = v;
            }
            else if (prlp2dt89_ieq(key, "SamplesLog2")) {
                int v; v = atoi(val); if (v >= 0 && v <= 3) prlp2dt89.samples_log2 = (unsigned char)v;
            }
            else if (prlp2dt89_ieq(key, "Fallback") || prlp2dt89_ieq(key, "Fallback5x7")) prlp2dt89.fallback_enabled = atoi(val) ? 1 : 0;
        }
        line = strtok((char *)0, "\r\n");
    }
    {
        PRLP2DTextStyle89 *d;
        d = prlp2dt89_find_style_mut("default");
        if (d) {
            if (!d->font[0]) prlp2dt89_copy(d->font, (unsigned int)sizeof(d->font), prlp2dt89.default_font);
            if (d->pixel_size <= 0 || d->pixel_size == 8) d->pixel_size = prlp2dt89.default_pixel_size;
        }
    }
    return 1;
}

static int prlp2dt89_resolve_font_path(const char *path, char *full, unsigned int cap)
{
    if (!path || !path[0] || !full || cap == 0U) return 0;
    if (strchr(path, '/') || strchr(path, '\\')) {
        FILE *probe;
        probe = fopen(path, "rb");
        if (probe) { fclose(probe); prlp2dt89_copy(full, cap, path); return 1; }
        return prlp2dt89_join(full, cap, prlp2dt89.root, "/", path);
    }
    return prlp2dt89_join(full, cap, prlp2dt89.root, "/fonts/", path);
}

int prlp2d_text89_load_font_file(const char *path)
{
    char full[PRLP2DT89_PATH_CAP];
    unsigned long n;
    int r;
    if (!prlp2dt89_resolve_font_path(path, full, (unsigned int)sizeof(full))) return 0;
    n = prlp2dt89_read_file(full, prlp2dt89.font_bytes, PRLP2DT89_FONT_BYTES_CAP);
    if (n == 0UL) { prlp2dt89.last_error = MFC_ERR_DECODE; return 0; }
    mfc_font_clear(&prlp2dt89.font);
    mfc_scratch_init(&prlp2dt89.scratch, prlp2dt89.sfnt_bytes, PRLP2DT89_SFNT_BYTES_CAP,
                     prlp2dt89.work_bytes, PRLP2DT89_WORK_BYTES_CAP);
    r = mfc_open_memory(&prlp2dt89.font, prlp2dt89.font_bytes, (mfc_u32)n, MFC_KIND_UNKNOWN, &prlp2dt89.scratch);
    if (r != MFC_OK) { prlp2dt89.last_error = r; prlp2dt89.font_loaded = 0; prlp2dt89.raster_ready = 0; return 0; }
    prlp2dt89.font_byte_count = n;
    prlp2dt89.font_loaded = 1;
    prlp2dt89.raster_ready = 0;
    prlp2dt89.raster_kind = 0;
    memset(prlp2dt89.atlas_pixels, 0, sizeof(prlp2dt89.atlas_pixels));
    if ((prlp2dt89.font.features & MFC_FEATURE_TTF_GLYF) != 0UL) {
        gwt_atlas_reset(&prlp2dt89.atlas, 0U);
        gwt_outline_reset(&prlp2dt89.outline);
        r = gwt_atlas_add_ascii(&prlp2dt89.font.ttf, &prlp2dt89.atlas, prlp2dt89.default_pixel_size,
                                prlp2dt89.samples_log2, &prlp2dt89.outline);
        if (r == GWT_OK || r == GWT_ERR_BUFFER_FULL) { prlp2dt89.raster_ready = 1; prlp2dt89.raster_kind = 1; }
    } else if ((prlp2dt89.font.features & MFC_FEATURE_OTF_CFF) != 0UL) {
        prlp2dotf89_reset(&prlp2dt89.otf_raster, prlp2dt89.default_pixel_size);
        prlp2dt89.raster_ready = 1;
        prlp2dt89.raster_kind = 2;
    }
    prlp2dt89.stats.font_loads++;
    return prlp2dt89.font_loaded;
}

int prlp2d_text89_select_font(const char *alias)
{
    PRLP2DTextFontDef89 *f;
    if (!alias || !alias[0]) alias = prlp2dt89.default_font;
    if (prlp2dt89.font_loaded && prlp2dt89_ieq(alias, prlp2dt89.active_font)) return 1;
    f = prlp2dt89_find_font_def(alias);
    if (!f) {
        if (prlp2dt89.font_path[0] && prlp2dt89_ieq(alias, "default")) {
            if (!prlp2d_text89_load_font_file(prlp2dt89.font_path)) return 0;
        } else return 0;
    } else {
        if (!prlp2d_text89_load_font_file(f->path)) return 0;
    }
    prlp2dt89_copy(prlp2dt89.active_font, (unsigned int)sizeof(prlp2dt89.active_font), alias);
    prlp2dt89.stats.font_switches++;
    return 1;
}

int prlp2d_text89_font_supported(const char *alias)
{
    return prlp2dt89_find_font_def(alias) != (PRLP2DTextFontDef89 *)0;
}

const char *prlp2d_text89_active_font_name(void) { return prlp2dt89.active_font; }
const char *prlp2d_text89_active_format_name(void)
{
    if (!prlp2dt89.font_loaded) return "none";
    return mfc_kind_name(prlp2dt89.font.source_kind);
}

int prlp2d_text89_init(const char *game_root, const char *config_text)
{
    prlp2dt89_defaults();
    prlp2dt89_copy(prlp2dt89.root, (unsigned int)sizeof(prlp2dt89.root), game_root ? game_root : "game");
    if (config_text) (void)prlp2d_text89_load_config_text(config_text);
    if (prlp2dt89.enabled) {
        if (prlp2dt89_find_font_def(prlp2dt89.default_font)) (void)prlp2d_text89_select_font(prlp2dt89.default_font);
        else if (prlp2dt89.font_path[0]) (void)prlp2d_text89_load_font_file(prlp2dt89.font_path);
    }
    prlp2dt89.ready = prlp2dt89.enabled ? 1 : 0;
    return 1;
}

void prlp2d_text89_shutdown(void)
{
    prlp2dt89.ready = 0;
    prlp2dt89.font_loaded = 0;
    prlp2dt89.raster_ready = 0;
    prlp2dt89.raster_kind = 0;
}

int prlp2d_text89_ready(void) { return prlp2dt89.ready; }
PRLP2DTextStack89 *prlp2d_text89_state(void) { return &prlp2dt89; }

void prlp2d_text89_set_output_provider(const PRLP2DTextOutputProvider89 *provider)
{
    if (provider) prlp2dt89.output = *provider;
    else memset(&prlp2dt89.output, 0, sizeof(prlp2dt89.output));
}

static unsigned int prlp2dt89_utf8_count(const char *text)
{
    const char *p;
    unsigned int n;
    if (!text) return 0U;
    p = text; n = 0U;
    while (*p) { unsigned long cp; cp = gwt_utf8_next(&p); if (cp != 0UL && cp != '\n') ++n; }
    return n;
}

static int prlp2dt89_measure_line(const char *text, int pixel_size, int letter_spacing, int *out_w, int *out_h)
{
    int w, h;
    unsigned int n;
    if (!text || !out_w || !out_h) return 0;
    if (pixel_size <= 0) pixel_size = prlp2dt89.default_pixel_size;
    if (prlp2dt89.raster_kind == 1 && prlp2dt89.font_loaded) {
        if (gwt_measure_utf8(&prlp2dt89.font.ttf, text, pixel_size, &w, &h) == GWT_OK) {
            n = prlp2dt89_utf8_count(text);
            if (n > 1U) w += (int)(n - 1U) * letter_spacing;
            *out_w = w; *out_h = h > 0 ? h : pixel_size; return 1;
        }
    } else if (prlp2dt89.raster_kind == 2 && prlp2dt89.font_loaded) {
        if (prlp2dotf89_measure_utf8(&prlp2dt89.otf_raster, &prlp2dt89.font.otf, text, pixel_size,
                                 letter_spacing, 0, &w, &h)) {
            *out_w = w; *out_h = h; return 1;
        }
    }
    {
        int scale;
        scale = pixel_size / 8; if (scale < 1) scale = 1;
        n = prlp2dt89_utf8_count(text);
        *out_w = (int)n * 6 * scale + (n > 1U ? (int)(n - 1U) * letter_spacing : 0);
        *out_h = 8 * scale;
    }
    return 1;
}

static int prlp2dt89_draw_ttf_line(const char *text, int x, int baseline, int pixel_size, int letter_spacing, unsigned long argb)
{
    unsigned short layout_count;
    unsigned short quad_count;
    unsigned short i;
    int r;
    int extra;
    if (!prlp2dt89.output.blit_alpha) return 0;
    if (prlp2dt89.atlas.glyph_count == 0U || pixel_size != prlp2dt89.default_pixel_size) {
        gwt_atlas_reset(&prlp2dt89.atlas, 0U);
        gwt_outline_reset(&prlp2dt89.outline);
    }
    r = gwt_atlas_add_utf8(&prlp2dt89.font.ttf, &prlp2dt89.atlas, text, pixel_size, prlp2dt89.samples_log2, &prlp2dt89.outline);
    if (r != GWT_OK && r != GWT_ERR_BUFFER_FULL) return 0;
    r = gwt_layout_utf8(&prlp2dt89.font.ttf, text, pixel_size, x, baseline,
                        prlp2dt89.layout, PRLP2DT89_MAX_LAYOUT, &layout_count);
    if (r != GWT_OK && r != GWT_ERR_BUFFER_FULL) return 0;
    extra = 0;
    for (i = 0U; i < layout_count; ++i) { prlp2dt89.layout[i].x += extra; extra += letter_spacing; }
    r = gwt_build_text_quads_utf8(&prlp2dt89.atlas, prlp2dt89.layout, layout_count,
                                  prlp2dt89.quads, PRLP2DT89_MAX_QUADS, &quad_count);
    if (r != GWT_OK && r != GWT_ERR_BUFFER_FULL) return 0;
    for (i = 0U; i < quad_count; ++i) {
        GWT_TextQuad *q;
        const unsigned char *mask;
        q = &prlp2dt89.quads[i];
        mask = prlp2dt89.atlas.pixels + (unsigned long)q->src_y * prlp2dt89.atlas.stride + q->src_x;
        if (prlp2dt89.output.blit_alpha(prlp2dt89.output.user, mask, (int)q->w, (int)q->h,
                                    (int)prlp2dt89.atlas.stride, q->dst_x, q->dst_y, argb) == PRLP2DT89_PROVIDER_HANDLED) {
            prlp2dt89.stats.glyph_blits++;
        }
    }
    return 1;
}

static int prlp2dt89_draw_otf_line(const char *text, int x, int baseline, int pixel_size, int letter_spacing, unsigned long argb)
{
    const char *p;
    int pen;
    if (!prlp2dt89.output.blit_alpha) return 0;
    if (prlp2dt89.otf_raster.pixel_size != pixel_size) prlp2dotf89_reset(&prlp2dt89.otf_raster, pixel_size);
    p = text; pen = x;
    while (*p) {
        unsigned long cp;
        const PRLP2DOTF89_Glyph *g;
        cp = gwt_utf8_next(&p);
        if (cp == 0UL) break;
        if (cp == '\n') continue;
        if (!prlp2dotf89_ensure_glyph(&prlp2dt89.otf_raster, &prlp2dt89.font.otf, cp, &g)) continue;
        if (g->w > 0U && g->h > 0U) {
            const unsigned char *mask;
            mask = prlp2dt89.otf_raster.pixels + (unsigned long)g->atlas_y * prlp2dt89.otf_raster.stride + g->atlas_x;
            if (prlp2dt89.output.blit_alpha(prlp2dt89.output.user, mask, g->w, g->h, prlp2dt89.otf_raster.stride,
                                        pen + g->bearing_x, baseline - g->bearing_top, argb) == PRLP2DT89_PROVIDER_HANDLED) {
                prlp2dt89.stats.glyph_blits++;
            }
        }
        pen += g->advance_px + letter_spacing;
    }
    prlp2dt89.stats.otf_glyph_rasters = prlp2dt89.otf_raster.glyph_count;
    return 1;
}

static int prlp2dt89_draw_fallback_line(const char *text, int x, int y, int pixel_size, int letter_spacing, unsigned long argb)
{
    int scale;
    int i;
    int row;
    int col;
    int cx;
    const char *bits;
    if (!prlp2dt89.fallback_enabled || !prlp2dt89.output.fill_rect) return 0;
    scale = pixel_size / 8;
    if (scale < 1) scale = 1;
    cx = x;
    for (i = 0; text[i] != '\0'; ++i) {
        for (row = 0; row < 7; ++row) {
            bits = prlp2dt89_font5x7(text[i], row);
            for (col = 0; col < 5; ++col) {
                if (bits[col] != '.') (void)prlp2dt89.output.fill_rect(prlp2dt89.output.user,
                                                                  cx + col * scale,
                                                                  y + row * scale,
                                                                  scale, scale, argb);
            }
        }
        cx += 6 * scale + letter_spacing;
    }
    return 1;
}

static int prlp2dt89_draw_line(const char *text, int x, int y, int pixel_size, int letter_spacing, unsigned long argb)
{
    int ok;
    ok = 0;
    if (prlp2dt89.raster_kind == 1 && prlp2dt89.font_loaded) ok = prlp2dt89_draw_ttf_line(text, x, y + pixel_size, pixel_size, letter_spacing, argb);
    else if (prlp2dt89.raster_kind == 2 && prlp2dt89.font_loaded) ok = prlp2dt89_draw_otf_line(text, x, y + pixel_size, pixel_size, letter_spacing, argb);
    if (ok) { prlp2dt89.stats.font_draw_calls++; return 1; }
    if (prlp2dt89_draw_fallback_line(text, x, y, pixel_size, letter_spacing, argb)) { prlp2dt89.stats.fallback_draw_calls++; return 1; }
    return 0;
}

static int prlp2dt89_append_char(char *dst, unsigned int cap, unsigned int *len, char c)
{
    if (!dst || !len || *len + 1U >= cap) return 0;
    dst[*len] = c; (*len)++; dst[*len] = '\0'; return 1;
}

static int prlp2dt89_append_text(char *dst, unsigned int cap, unsigned int *len, const char *src)
{
    unsigned int i;
    if (!src) return 1;
    i = 0U;
    while (src[i]) { if (!prlp2dt89_append_char(dst, cap, len, src[i])) return 0; ++i; }
    return 1;
}

static int prlp2dt89_wrap_text(const char *text, int max_width, int pixel_size, int letter_spacing,
                           char *out, unsigned int out_cap, unsigned long *line_count)
{
    char word[PRLP2DT89_TEXT_CAP];
    char linebuf[PRLP2DT89_TEXT_CAP];
    unsigned int wi, li, oi;
    const char *p;
    unsigned long lines;
    int line_w, word_w, dummy_h;
    if (!text || !out || out_cap == 0U) return 0;
    if (max_width <= 0) { prlp2dt89_copy(out, out_cap, text); if (line_count) *line_count = 1UL; return 1; }
    out[0] = '\0'; word[0] = '\0'; linebuf[0] = '\0'; wi = 0U; li = 0U; oi = 0U; lines = 1UL; p = text;
    while (1) {
        char c;
        c = *p;
        if (c != '\0' && c != ' ' && c != '\t' && c != '\n' && c != '\r') {
            if (wi + 1U < sizeof(word)) { word[wi++] = c; word[wi] = '\0'; }
            ++p; continue;
        }
        if (wi > 0U) {
            (void)prlp2dt89_measure_line(linebuf, pixel_size, letter_spacing, &line_w, &dummy_h);
            (void)prlp2dt89_measure_line(word, pixel_size, letter_spacing, &word_w, &dummy_h);
            if (li > 0U && line_w + (pixel_size / 3) + word_w > max_width) {
                if (!prlp2dt89_append_char(out, out_cap, &oi, '\n')) return 0;
                lines++; li = 0U; linebuf[0] = '\0';
            } else if (li > 0U) {
                if (!prlp2dt89_append_char(out, out_cap, &oi, ' ')) return 0;
                if (li + 1U < sizeof(linebuf)) { linebuf[li++] = ' '; linebuf[li] = '\0'; }
            }
            if (!prlp2dt89_append_text(out, out_cap, &oi, word)) return 0;
            {
                unsigned int k;
                k = 0U; while (word[k] && li + 1U < sizeof(linebuf)) linebuf[li++] = word[k++]; linebuf[li] = '\0';
            }
            wi = 0U; word[0] = '\0';
        }
        if (c == '\n') {
            if (!prlp2dt89_append_char(out, out_cap, &oi, '\n')) return 0;
            lines++; li = 0U; linebuf[0] = '\0';
        }
        if (c == '\0') break;
        ++p;
    }
    if (line_count) *line_count = lines;
    return 1;
}

static int prlp2dt89_draw_effect_line(const char *text, int x, int y, const PRLP2DTextStyle89 *s, unsigned long color)
{
    return prlp2dt89_draw_line(text, x, y, s->pixel_size, s->letter_spacing, color);
}

static int prlp2dt89_draw_one_line(const char *text, int x, int y, const PRLP2DTextStyle89 *s)
{
    int r;
    int d;
    r = 1;
    if ((s->shadow_x != 0 || s->shadow_y != 0) && ((s->shadow_color >> 24) & 0xFFUL) != 0UL)
        r = prlp2dt89_draw_effect_line(text, x + s->shadow_x, y + s->shadow_y, s, s->shadow_color) && r;
    if (s->outline_px > 0 && ((s->outline_color >> 24) & 0xFFUL) != 0UL) {
        for (d = 1; d <= s->outline_px; ++d) {
            r = prlp2dt89_draw_effect_line(text, x - d, y, s, s->outline_color) && r;
            r = prlp2dt89_draw_effect_line(text, x + d, y, s, s->outline_color) && r;
            r = prlp2dt89_draw_effect_line(text, x, y - d, s, s->outline_color) && r;
            r = prlp2dt89_draw_effect_line(text, x, y + d, s, s->outline_color) && r;
            r = prlp2dt89_draw_effect_line(text, x - d, y - d, s, s->outline_color) && r;
            r = prlp2dt89_draw_effect_line(text, x + d, y - d, s, s->outline_color) && r;
            r = prlp2dt89_draw_effect_line(text, x - d, y + d, s, s->outline_color) && r;
            r = prlp2dt89_draw_effect_line(text, x + d, y + d, s, s->outline_color) && r;
        }
    }
    r = prlp2dt89_draw_effect_line(text, x, y, s, s->color) && r;
    return r;
}

int prlp2d_text89_draw_style(const char *text, int x, int y, int w, int h, const char *style_name)
{
    const PRLP2DTextStyle89 *base;
    PRLP2DTextStyle89 style;
    char wrapped[PRLP2DT89_WRAP_CAP];
    char line[PRLP2DT89_TEXT_CAP];
    const char *p;
    int max_width;
    int line_h;
    int total_h;
    int draw_y;
    unsigned long lines;
    int ok;
    if (!prlp2dt89.ready || !text) return 0;
    base = prlp2d_text89_find_style(style_name);
    if (!base) return 0;
    style = *base;
    if (style.pixel_size <= 0) style.pixel_size = prlp2dt89.default_pixel_size;
    if (style.font[0]) (void)prlp2d_text89_select_font(style.font);
    else if (prlp2dt89.default_font[0]) (void)prlp2d_text89_select_font(prlp2dt89.default_font);
    max_width = style.max_width > 0 ? style.max_width : w;
    if ((style.wrap || max_width > 0) && max_width > 0) {
        if (!prlp2dt89_wrap_text(text, max_width, style.pixel_size, style.letter_spacing, wrapped, sizeof(wrapped), &lines)) return 0;
    } else {
        prlp2dt89_copy(wrapped, (unsigned int)sizeof(wrapped), text);
        lines = 1UL;
        {
            const char *q;
            q = wrapped; while (*q) { if (*q == '\n') ++lines; ++q; }
        }
    }
    line_h = style.pixel_size + style.line_spacing;
    if (line_h < 1) line_h = 1;
    total_h = (int)lines * line_h;
    draw_y = y;
    if (h > 0 && style.valign == PRLP2DT89_VALIGN_MIDDLE) draw_y += (h - total_h) / 2;
    else if (h > 0 && style.valign == PRLP2DT89_VALIGN_BOTTOM) draw_y += h - total_h;
    p = wrapped; ok = 1;
    while (1) {
        unsigned int li;
        int lw, lh, draw_x;
        li = 0U;
        while (*p && *p != '\n' && li + 1U < sizeof(line)) line[li++] = *p++;
        line[li] = '\0';
        (void)prlp2dt89_measure_line(line, style.pixel_size, style.letter_spacing, &lw, &lh);
        draw_x = x;
        if (max_width > 0 && style.align == PRLP2DT89_ALIGN_CENTER) draw_x += (max_width - lw) / 2;
        else if (max_width > 0 && style.align == PRLP2DT89_ALIGN_RIGHT) draw_x += max_width - lw;
        if (line[0]) ok = prlp2dt89_draw_one_line(line, draw_x, draw_y, &style) && ok;
        draw_y += line_h;
        if (*p == '\n') { ++p; prlp2dt89.stats.wrapped_lines++; continue; }
        break;
    }
    prlp2dt89.stats.draw_calls++;
    return ok;
}

int prlp2d_text89_draw(const char *text, int x, int y, int pixel_size, unsigned long argb)
{
    PRLP2DTextStyle89 s;
    const PRLP2DTextStyle89 *d;
    d = prlp2d_text89_find_style(prlp2dt89.default_style);
    if (d) s = *d; else prlp2dt89_style_defaults(&s, "compat");
    s.pixel_size = pixel_size > 0 ? pixel_size : prlp2dt89.default_pixel_size;
    s.color = argb;
    s.wrap = 0; s.max_width = 0; s.align = PRLP2DT89_ALIGN_LEFT; s.valign = PRLP2DT89_VALIGN_TOP;
    if (s.font[0]) (void)prlp2d_text89_select_font(s.font);
    return prlp2dt89_draw_one_line(text, x, y, &s) ? (++prlp2dt89.stats.draw_calls, 1) : 0;
}

int prlp2d_text89_measure(const char *text, int pixel_size, int *out_w, int *out_h)
{
    if (!text || !out_w || !out_h) return 0;
    return prlp2dt89_measure_line(text, pixel_size > 0 ? pixel_size : prlp2dt89.default_pixel_size, 0, out_w, out_h);
}

int prlp2d_text89_measure_style(const char *text, const char *style_name, int max_width, int *out_w, int *out_h)
{
    const PRLP2DTextStyle89 *s;
    char wrapped[PRLP2DT89_WRAP_CAP];
    const char *p;
    char line[PRLP2DT89_TEXT_CAP];
    int mw, total_h, line_h;
    unsigned long lines;
    if (!text || !out_w || !out_h) return 0;
    s = prlp2d_text89_find_style(style_name);
    if (!s) return 0;
    if (s->font[0]) (void)prlp2d_text89_select_font(s->font);
    if (max_width <= 0) max_width = s->max_width;
    if ((s->wrap || max_width > 0) && max_width > 0) {
        if (!prlp2dt89_wrap_text(text, max_width, s->pixel_size, s->letter_spacing, wrapped, sizeof(wrapped), &lines)) return 0;
    } else { prlp2dt89_copy(wrapped, sizeof(wrapped), text); lines = 1UL; { const char *q; q = wrapped; while (*q) { if (*q == '\n') ++lines; ++q; } } }
    mw = 0; p = wrapped;
    while (1) {
        unsigned int li; int lw, lh;
        li = 0U; while (*p && *p != '\n' && li + 1U < sizeof(line)) line[li++] = *p++; line[li] = '\0';
        (void)prlp2dt89_measure_line(line, s->pixel_size, s->letter_spacing, &lw, &lh); if (lw > mw) mw = lw;
        if (*p == '\n') { ++p; continue; } break;
    }
    line_h = s->pixel_size + s->line_spacing; if (line_h < 1) line_h = 1;
    total_h = (int)lines * line_h;
    *out_w = mw; *out_h = total_h; return 1;
}

static PRLP2DTextDisplayable89 *prlp2dt89_find_displayable(const char *tag)
{
    unsigned int i;
    if (!tag) return (PRLP2DTextDisplayable89 *)0;
    for (i = 0U; i < PRLP2DT89_DISPLAYABLES; ++i) {
        if (prlp2dt89.displayables[i].used && strcmp(prlp2dt89.displayables[i].tag, tag) == 0) return &prlp2dt89.displayables[i];
    }
    return (PRLP2DTextDisplayable89 *)0;
}

int prlp2d_text89_show(const char *tag, const char *text, int x, int y, int pixel_size, unsigned long argb)
{
    PRLP2DTextDisplayable89 *d;
    unsigned int i;
    if (!prlp2dt89.ready || !tag || !tag[0] || !text) return 0;
    d = prlp2dt89_find_displayable(tag);
    if (!d) { for (i = 0U; i < PRLP2DT89_DISPLAYABLES; ++i) if (!prlp2dt89.displayables[i].used) { d = &prlp2dt89.displayables[i]; break; } }
    if (!d) return 0;
    memset(d, 0, sizeof(*d));
    prlp2dt89_copy(d->tag, (unsigned int)sizeof(d->tag), tag);
    prlp2dt89_copy(d->text, (unsigned int)sizeof(d->text), text);
    d->x = x; d->y = y; d->pixel_size = pixel_size > 0 ? pixel_size : prlp2dt89.default_pixel_size;
    d->color = argb; d->visible = 1U; d->used = 1U;
    prlp2dt89.stats.show_calls++;
    return 1;
}

int prlp2d_text89_show_style(const char *tag, const char *text, int x, int y, int w, int h, const char *style_name)
{
    PRLP2DTextDisplayable89 *d;
    unsigned int i;
    if (!prlp2dt89.ready || !tag || !tag[0] || !text) return 0;
    d = prlp2dt89_find_displayable(tag);
    if (!d) { for (i = 0U; i < PRLP2DT89_DISPLAYABLES; ++i) if (!prlp2dt89.displayables[i].used) { d = &prlp2dt89.displayables[i]; break; } }
    if (!d) return 0;
    memset(d, 0, sizeof(*d));
    prlp2dt89_copy(d->tag, (unsigned int)sizeof(d->tag), tag);
    prlp2dt89_copy(d->text, (unsigned int)sizeof(d->text), text);
    prlp2dt89_copy(d->style, (unsigned int)sizeof(d->style), style_name && style_name[0] ? style_name : prlp2dt89.default_style);
    d->x = x; d->y = y; d->w = w; d->h = h; d->visible = 1U; d->used = 1U;
    prlp2dt89.stats.show_calls++;
    return 1;
}

int prlp2d_text89_hide(const char *tag)
{
    PRLP2DTextDisplayable89 *d;
    d = prlp2dt89_find_displayable(tag);
    if (!d) return 0;
    d->visible = 0U; return 1;
}

void prlp2d_text89_render_displayables(void)
{
    unsigned int i;
    for (i = 0U; i < PRLP2DT89_DISPLAYABLES; ++i) {
        PRLP2DTextDisplayable89 *d;
        d = &prlp2dt89.displayables[i];
        if (!d->used || !d->visible) continue;
        if (d->style[0]) (void)prlp2d_text89_draw_style(d->text, d->x, d->y, d->w, d->h, d->style);
        else (void)prlp2d_text89_draw(d->text, d->x, d->y, d->pixel_size, d->color);
    }
}

static void prlp2dt89_underscores_to_spaces(char *s)
{
    unsigned int i;
    if (!s) return;
    for (i = 0U; s[i]; ++i) if (s[i] == '_') s[i] = ' ';
}

static int prlp2dt89_dro_show(void *user, const DRO89_Call *call)
{
    char tag[PRLP2DT89_TAG_CAP];
    char text[PRLP2DT89_TEXT_CAP];
    char style[PRLP2DT89_NAME_CAP];
    const char *spec;
    const char *colon;
    const char *at;
    (void)user;
    if (!call || call->macro_id != DRO89_MACRO_SHOW || call->argc < 2) return DRO89_PROVIDER_DECLINE;
    spec = call->argv[0];
    if (!spec) return DRO89_PROVIDER_DECLINE;
    style[0] = '\0';
    if (prlp2dt89_ieq(spec, "text")) prlp2dt89_copy(tag, (unsigned int)sizeof(tag), "text");
    else if (strncmp(spec, "text", 4U) == 0) {
        at = strchr(spec, '@'); colon = strchr(spec, ':');
        if (at) {
            const char *end;
            unsigned int n;
            end = colon && colon > at ? colon : spec + strlen(spec);
            n = (unsigned int)(end - (at + 1)); if (n >= sizeof(style)) n = sizeof(style) - 1U;
            memcpy(style, at + 1, n); style[n] = '\0';
        }
        if (colon && colon[1]) prlp2dt89_copy(tag, (unsigned int)sizeof(tag), colon + 1);
        else prlp2dt89_copy(tag, (unsigned int)sizeof(tag), "text");
    } else return DRO89_PROVIDER_DECLINE;
    prlp2dt89_copy(text, (unsigned int)sizeof(text), call->argv[1]);
    prlp2dt89_underscores_to_spaces(text);
    if (style[0]) return prlp2d_text89_show_style(tag, text, 8, 24, 304, 0, style) ? DRO89_PROVIDER_HANDLED : DRO89_PROVIDER_ERROR;
    return prlp2d_text89_show_style(tag, text, 8, 24, 304, 0, prlp2dt89.default_style) ? DRO89_PROVIDER_HANDLED : DRO89_PROVIDER_ERROR;
}

int prlp2d_text89_register_droverb(DroVerb89 *droverbs, int priority)
{
    if (!droverbs) return 0;
    return dro89_register_provider(droverbs, "show", priority, prlp2dt89_dro_show, &prlp2dt89);
}

void prlp2d_text89_get_stats(PRLP2DTextStats89 *out_stats)
{
    if (out_stats) *out_stats = prlp2dt89.stats;
}
