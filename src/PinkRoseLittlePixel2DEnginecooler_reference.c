/*
   PinkRoseLittlePixel2DEngine_RUNNER - single-file C89 Win32 2D engine prototype
   License: CC0 / Public Domain style.
   Goals:
   - Win32 GDI framebuffer, no SDL, no heap requirement in runtime objects.
   - RPY-like bootstrap script.
   - DDSL2-like one-line game mechanics.
   - FPI-like simple AI rules inspired by FPS Creator.
   Build Win32 32-bit with MSYS2 MinGW32:
     gcc -std=c89 -Wall -Wextra -pedantic -O2 src/PinkRoseLittlePixel2DEngine.c -lgdi32 -luser32 -lkernel32 -o bin/PinkRoseLittlePixel2DEngine.exe
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#define PRLP2D_MAX_ENTITIES 64
#define PRLP2D_MAX_RULES    128
#define PRLP2D_MAX_TEXT     256
#define PRLP2D_W            640
#define PRLP2D_H            360
#define PRLP2D_FP_SHIFT     16
#define PRLP2D_FP_ONE       (1L<<PRLP2D_FP_SHIFT)
#define PRLP2D_KEY_LEFT     0
#define PRLP2D_KEY_RIGHT    1
#define PRLP2D_KEY_UP       2
#define PRLP2D_KEY_DOWN     3
#define PRLP2D_KEY_ACT      4
#define PRLP2D_KEY_COUNT    5

#define PRLP2D_RULE_NONE       0
#define PRLP2D_RULE_SEE_CHASE  1
#define PRLP2D_RULE_WANDER     2
#define PRLP2D_RULE_DAMAGE     3
#define PRLP2D_RULE_PATROL     4

typedef long prlp2dfix;

typedef struct PRLP2D_Color {
    unsigned char r, g, b, a;
} PRLP2D_Color;

typedef struct PRLP2D_Entity {
    int used;
    char name[32];
    char ai_file[96];
    prlp2dfix x, y, w, h;
    prlp2dfix vx, vy;
    prlp2dfix speed;
    int hp;
    int solid;
    int ai_enabled;
    int state;
    int patrol_phase;
    PRLP2D_Color color;
} PRLP2D_Entity;

typedef struct PRLP2D_Rule {
    int used;
    char owner[32];
    int type;
    int target;
    int value;
} PRLP2D_Rule;

typedef struct PRLP2D_World {
    PRLP2D_Entity ent[PRLP2D_MAX_ENTITIES];
    PRLP2D_Rule rules[PRLP2D_MAX_RULES];
    int key[PRLP2D_KEY_COUNT];
    int running;
    unsigned int frame;
    PRLP2D_Color clear;
    char text[PRLP2D_MAX_TEXT];
} PRLP2D_World;

static PRLP2D_World g_world;
static unsigned int g_pixels[PRLP2D_W * PRLP2D_H];

static prlp2dfix prlp2d_from_int(int v) { return ((prlp2dfix)v) << PRLP2D_FP_SHIFT; }
static int prlp2d_to_int(prlp2dfix v) { return (int)(v >> PRLP2D_FP_SHIFT); }
static prlp2dfix prlp2d_abs(prlp2dfix v) { return v < 0 ? -v : v; }

static char *prlp2d_ltrim(char *s)
{
    while (*s && isspace((unsigned char)*s)) s++;
    return s;
}

static void prlp2d_rtrim(char *s)
{
    size_t n;
    n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) {
        s[n - 1] = '\0';
        n--;
    }
}


static void prlp2d_strcopy(char *dst, size_t cap, const char *src)
{
    size_t i;
    if (cap == 0u) return;
    for (i = 0u; i + 1u < cap && src[i] != '\0'; ++i) dst[i] = src[i];
    dst[i] = '\0';
}

static int prlp2d_starts(const char *s, const char *p)
{
    return strncmp(s, p, strlen(p)) == 0;
}

static unsigned int prlp2d_rgb(PRLP2D_Color c)
{
    return ((unsigned int)c.r << 16) | ((unsigned int)c.g << 8) | (unsigned int)c.b;
}

static void prlp2d_world_init(void)
{
    int i;
    memset(&g_world, 0, sizeof(g_world));
    for (i = 0; i < PRLP2D_MAX_ENTITIES; ++i) {
        g_world.ent[i].hp = 100;
        g_world.ent[i].speed = prlp2d_from_int(2);
        g_world.ent[i].color.r = 255;
        g_world.ent[i].color.g = 255;
        g_world.ent[i].color.b = 255;
        g_world.ent[i].color.a = 255;
    }
    g_world.clear.r = 10;
    g_world.clear.g = 12;
    g_world.clear.b = 20;
    g_world.clear.a = 255;
    g_world.running = 1;
    strcpy(g_world.text, "PinkRoseLittlePixel2DEngine: RPY + DDSL2 + FPI runner");
}

static int prlp2d_find_entity(const char *name)
{
    int i;
    for (i = 0; i < PRLP2D_MAX_ENTITIES; ++i) {
        if (g_world.ent[i].used && strcmp(g_world.ent[i].name, name) == 0) return i;
    }
    return -1;
}

static int prlp2d_add_entity(const char *name)
{
    int i, f;
    f = prlp2d_find_entity(name);
    if (f >= 0) return f;
    for (i = 0; i < PRLP2D_MAX_ENTITIES; ++i) {
        if (!g_world.ent[i].used) {
            memset(&g_world.ent[i], 0, sizeof(g_world.ent[i]));
            g_world.ent[i].used = 1;
            prlp2d_strcopy(g_world.ent[i].name, sizeof(g_world.ent[i].name), name);
            g_world.ent[i].x = prlp2d_from_int(40 + i * 16);
            g_world.ent[i].y = prlp2d_from_int(40 + i * 12);
            g_world.ent[i].w = prlp2d_from_int(24);
            g_world.ent[i].h = prlp2d_from_int(24);
            g_world.ent[i].speed = prlp2d_from_int(2);
            g_world.ent[i].hp = 100;
            g_world.ent[i].solid = 1;
            g_world.ent[i].color.r = (unsigned char)(80 + (i * 37) % 160);
            g_world.ent[i].color.g = (unsigned char)(80 + (i * 73) % 160);
            g_world.ent[i].color.b = (unsigned char)(80 + (i * 29) % 160);
            g_world.ent[i].color.a = 255;
            return i;
        }
    }
    return -1;
}

static void prlp2d_add_rule(const char *owner, int type, int target, int value)
{
    int i;
    for (i = 0; i < PRLP2D_MAX_RULES; ++i) {
        if (!g_world.rules[i].used) {
            memset(&g_world.rules[i], 0, sizeof(g_world.rules[i]));
            g_world.rules[i].used = 1;
            prlp2d_strcopy(g_world.rules[i].owner, sizeof(g_world.rules[i].owner), owner);
            g_world.rules[i].type = type;
            g_world.rules[i].target = target;
            g_world.rules[i].value = value;
            return;
        }
    }
}

static void prlp2d_draw_rect(int x, int y, int w, int h, unsigned int color)
{
    int yy, xx, x2, y2;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    x2 = x + w;
    y2 = y + h;
    if (x2 > PRLP2D_W) x2 = PRLP2D_W;
    if (y2 > PRLP2D_H) y2 = PRLP2D_H;
    if (w <= 0 || h <= 0) return;
    for (yy = y; yy < y2; ++yy) {
        for (xx = x; xx < x2; ++xx) {
            g_pixels[yy * PRLP2D_W + xx] = color;
        }
    }
}

static void prlp2d_render(void)
{
    int i;
    unsigned int bg;
    bg = prlp2d_rgb(g_world.clear);
    for (i = 0; i < PRLP2D_W * PRLP2D_H; ++i) g_pixels[i] = bg;
    prlp2d_draw_rect(0, PRLP2D_H - 32, PRLP2D_W, 32, 0x101018u);
    for (i = 0; i < PRLP2D_MAX_ENTITIES; ++i) {
        PRLP2D_Entity *e;
        e = &g_world.ent[i];
        if (e->used) {
            int x, y, w, h;
            x = prlp2d_to_int(e->x);
            y = prlp2d_to_int(e->y);
            w = prlp2d_to_int(e->w);
            h = prlp2d_to_int(e->h);
            prlp2d_draw_rect(x + 2, y + 2, w, h, 0x000000u);
            prlp2d_draw_rect(x, y, w, h, prlp2d_rgb(e->color));
            if (e->hp > 0) {
                int hpw;
                hpw = (w * e->hp) / 100;
                if (hpw < 0) hpw = 0;
                if (hpw > w) hpw = w;
                prlp2d_draw_rect(x, y - 5, hpw, 3, 0x00ff60u);
            }
        }
    }
}

static prlp2dfix prlp2d_dist_manhattan(PRLP2D_Entity *a, PRLP2D_Entity *b)
{
    return prlp2d_abs(a->x - b->x) + prlp2d_abs(a->y - b->y);
}

static void prlp2d_move_towards(PRLP2D_Entity *e, PRLP2D_Entity *target, prlp2dfix speed)
{
    if (e->x < target->x) e->vx += speed;
    if (e->x > target->x) e->vx -= speed;
    if (e->y < target->y) e->vy += speed;
    if (e->y > target->y) e->vy -= speed;
}

static void prlp2d_apply_ai(void)
{
    int i;
    for (i = 0; i < PRLP2D_MAX_RULES; ++i) {
        PRLP2D_Rule *r;
        int oi, ti;
        PRLP2D_Entity *o;
        r = &g_world.rules[i];
        if (!r->used) continue;
        oi = prlp2d_find_entity(r->owner);
        if (oi < 0) continue;
        o = &g_world.ent[oi];
        if (!o->ai_enabled) continue;
        if (r->type == PRLP2D_RULE_SEE_CHASE) {
            ti = r->target;
            if (ti >= 0 && ti < PRLP2D_MAX_ENTITIES && g_world.ent[ti].used) {
                if (prlp2d_dist_manhattan(o, &g_world.ent[ti]) < prlp2d_from_int(r->value)) {
                    prlp2d_move_towards(o, &g_world.ent[ti], o->speed / 8);
                    o->state = 1;
                }
            }
        } else if (r->type == PRLP2D_RULE_DAMAGE) {
            ti = r->target;
            if (ti >= 0 && ti < PRLP2D_MAX_ENTITIES && g_world.ent[ti].used) {
                if (prlp2d_dist_manhattan(o, &g_world.ent[ti]) < prlp2d_from_int(34)) {
                    if ((g_world.frame % 20u) == 0u && g_world.ent[ti].hp > 0) g_world.ent[ti].hp -= r->value;
                }
            }
        } else if (r->type == PRLP2D_RULE_WANDER) {
            int phase;
            phase = (int)((g_world.frame / 90u) % 4u);
            if (phase == 0) o->vx += o->speed / 16;
            else if (phase == 1) o->vy += o->speed / 16;
            else if (phase == 2) o->vx -= o->speed / 16;
            else o->vy -= o->speed / 16;
        } else if (r->type == PRLP2D_RULE_PATROL) {
            int phase2;
            phase2 = (int)((g_world.frame / 120u) % 2u);
            if (phase2 == 0) o->vx += o->speed / 12;
            else o->vx -= o->speed / 12;
        }
    }
}

static void prlp2d_update(void)
{
    int i, p;
    PRLP2D_Entity *player;
    p = prlp2d_find_entity("player");
    if (p >= 0) {
        player = &g_world.ent[p];
        player->vx = 0;
        player->vy = 0;
        if (g_world.key[PRLP2D_KEY_LEFT])  player->vx -= player->speed;
        if (g_world.key[PRLP2D_KEY_RIGHT]) player->vx += player->speed;
        if (g_world.key[PRLP2D_KEY_UP])    player->vy -= player->speed;
        if (g_world.key[PRLP2D_KEY_DOWN])  player->vy += player->speed;
    }
    for (i = 0; i < PRLP2D_MAX_ENTITIES; ++i) {
        if (g_world.ent[i].used && strcmp(g_world.ent[i].name, "player") != 0) {
            g_world.ent[i].vx = 0;
            g_world.ent[i].vy = 0;
        }
    }
    prlp2d_apply_ai();
    for (i = 0; i < PRLP2D_MAX_ENTITIES; ++i) {
        PRLP2D_Entity *e;
        e = &g_world.ent[i];
        if (!e->used) continue;
        e->x += e->vx;
        e->y += e->vy;
        if (e->x < 0) e->x = 0;
        if (e->y < 0) e->y = 0;
        if (e->x + e->w > prlp2d_from_int(PRLP2D_W)) e->x = prlp2d_from_int(PRLP2D_W) - e->w;
        if (e->y + e->h > prlp2d_from_int(PRLP2D_H - 32)) e->y = prlp2d_from_int(PRLP2D_H - 32) - e->h;
    }
    g_world.frame++;
}

static void prlp2d_parse_ddsl2_line(char *line)
{
    char cmd[32], name[32];
    int x, y, w, h, r, g, b, sp;
    char *s;
    s = prlp2d_ltrim(line);
    prlp2d_rtrim(s);
    if (*s == '\0' || *s == '#') return;
    if (sscanf(s, "entity %31s at %d %d size %d %d color %d %d %d speed %d", name, &x, &y, &w, &h, &r, &g, &b, &sp) == 9) {
        int id;
        id = prlp2d_add_entity(name);
        if (id >= 0) {
            g_world.ent[id].x = prlp2d_from_int(x);
            g_world.ent[id].y = prlp2d_from_int(y);
            g_world.ent[id].w = prlp2d_from_int(w);
            g_world.ent[id].h = prlp2d_from_int(h);
            g_world.ent[id].color.r = (unsigned char)r;
            g_world.ent[id].color.g = (unsigned char)g;
            g_world.ent[id].color.b = (unsigned char)b;
            g_world.ent[id].speed = prlp2d_from_int(sp);
        }
        return;
    }
    if (sscanf(s, "%31s", cmd) == 1) {
        if (strcmp(cmd, "clear") == 0) {
            if (sscanf(s, "clear %d %d %d", &r, &g, &b) == 3) {
                g_world.clear.r = (unsigned char)r;
                g_world.clear.g = (unsigned char)g;
                g_world.clear.b = (unsigned char)b;
            }
        }
    }
}

static void prlp2d_load_ddsl2(const char *path)
{
    FILE *fp;
    char line[256];
    fp = fopen(path, "r");
    if (!fp) return;
    while (fgets(line, sizeof(line), fp)) prlp2d_parse_ddsl2_line(line);
    fclose(fp);
}

static void prlp2d_parse_fpi_line(const char *owner, char *line)
{
    char target[32];
    int value;
    char *s;
    s = prlp2d_ltrim(line);
    prlp2d_rtrim(s);
    if (*s == '\0' || *s == '#') return;
    if (sscanf(s, "see %31s range %d chase", target, &value) == 2) {
        int tid;
        tid = prlp2d_find_entity(target);
        prlp2d_add_rule(owner, PRLP2D_RULE_SEE_CHASE, tid, value);
        return;
    }
    if (sscanf(s, "damage %31s %d", target, &value) == 2) {
        int tid2;
        tid2 = prlp2d_find_entity(target);
        prlp2d_add_rule(owner, PRLP2D_RULE_DAMAGE, tid2, value);
        return;
    }
    if (prlp2d_starts(s, "wander")) {
        prlp2d_add_rule(owner, PRLP2D_RULE_WANDER, -1, 0);
        return;
    }
    if (prlp2d_starts(s, "patrol")) {
        prlp2d_add_rule(owner, PRLP2D_RULE_PATROL, -1, 0);
        return;
    }
}

static void prlp2d_load_fpi_for_entity(const char *owner, const char *path)
{
    FILE *fp;
    char line[256];
    int id;
    id = prlp2d_find_entity(owner);
    if (id >= 0) {
        g_world.ent[id].ai_enabled = 1;
        prlp2d_strcopy(g_world.ent[id].ai_file, sizeof(g_world.ent[id].ai_file), path);
    }
    fp = fopen(path, "r");
    if (!fp) return;
    while (fgets(line, sizeof(line), fp)) prlp2d_parse_fpi_line(owner, line);
    fclose(fp);
}

static void prlp2d_parse_rpy_line(char *line, const char *base)
{
    char a[96], b[96];
    int r, g, bl;
    char *s;
    char full[256];
    (void)base;
    s = prlp2d_ltrim(line);
    prlp2d_rtrim(s);
    if (*s == '\0' || *s == '#') return;
    if (sscanf(s, "mechanics \"%95[^\"]\"", a) == 1) {
        sprintf(full, "game/%s", a);
        prlp2d_load_ddsl2(full);
        return;
    }
    if (sscanf(s, "ai \"%95[^\"]\" \"%95[^\"]\"", a, b) == 2) {
        sprintf(full, "game/%s", b);
        prlp2d_load_fpi_for_entity(a, full);
        return;
    }
    if (sscanf(s, "scene color %d %d %d", &r, &g, &bl) == 3) {
        g_world.clear.r = (unsigned char)r;
        g_world.clear.g = (unsigned char)g;
        g_world.clear.b = (unsigned char)bl;
        return;
    }
    if (sscanf(s, "say %95[^\n]", a) == 1) {
        prlp2d_strcopy(g_world.text, sizeof(g_world.text), a);
        return;
    }
}

static void prlp2d_load_rpy(const char *path)
{
    FILE *fp;
    char line[256];
    fp = fopen(path, "r");
    if (!fp) {
        prlp2d_load_ddsl2("game/mechanics.ddsl2");
        prlp2d_load_fpi_for_entity("zombie", "game/zombie.fpi");
        return;
    }
    while (fgets(line, sizeof(line), fp)) prlp2d_parse_rpy_line(line, "game");
    fclose(fp);
}

#ifndef _WIN32
int main(int argc, char **argv)
{
    FILE *ppm;
    int f, x, y;
    (void)argc; (void)argv;
    prlp2d_world_init();
    prlp2d_load_rpy("game/main.rpy");
    for (f = 0; f < 60; ++f) {
        if (f < 40) g_world.key[PRLP2D_KEY_RIGHT] = 1; else g_world.key[PRLP2D_KEY_RIGHT] = 0;
        prlp2d_update();
    }
    prlp2d_render();
    ppm = fopen("bin/PinkRoseLittlePixel2DEngine_preview.ppm", "wb");
    if (ppm) {
        fprintf(ppm, "P6\n%d %d\n255\n", PRLP2D_W, PRLP2D_H);
        for (y = 0; y < PRLP2D_H; ++y) {
            for (x = 0; x < PRLP2D_W; ++x) {
                unsigned int c = g_pixels[y * PRLP2D_W + x];
                fputc((int)((c >> 16) & 255), ppm);
                fputc((int)((c >> 8) & 255), ppm);
                fputc((int)(c & 255), ppm);
            }
        }
        fclose(ppm);
    }
    printf("PinkRoseLittlePixel2DEngine native smoke test OK. Preview: bin/PinkRoseLittlePixel2DEngine_preview.ppm\n");
    return 0;
}
#else
static HWND g_hwnd;
static BITMAPINFO g_bmi;

static void prlp2d_win_present(HDC hdc)
{
    StretchDIBits(hdc, 0, 0, PRLP2D_W * 2, PRLP2D_H * 2, 0, 0, PRLP2D_W, PRLP2D_H, g_pixels, &g_bmi, DIB_RGB_COLORS, SRCCOPY);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(230,230,255));
    TextOutA(hdc, 8, PRLP2D_H * 2 - 24, g_world.text, (int)strlen(g_world.text));
}

static LRESULT CALLBACK prlp2d_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    (void)lp;
    switch (msg) {
    case WM_KEYDOWN:
        if (wp == VK_LEFT || wp == 'A') g_world.key[PRLP2D_KEY_LEFT] = 1;
        if (wp == VK_RIGHT || wp == 'D') g_world.key[PRLP2D_KEY_RIGHT] = 1;
        if (wp == VK_UP || wp == 'W') g_world.key[PRLP2D_KEY_UP] = 1;
        if (wp == VK_DOWN || wp == 'S') g_world.key[PRLP2D_KEY_DOWN] = 1;
        if (wp == VK_SPACE) g_world.key[PRLP2D_KEY_ACT] = 1;
        if (wp == VK_ESCAPE) PostQuitMessage(0);
        return 0;
    case WM_KEYUP:
        if (wp == VK_LEFT || wp == 'A') g_world.key[PRLP2D_KEY_LEFT] = 0;
        if (wp == VK_RIGHT || wp == 'D') g_world.key[PRLP2D_KEY_RIGHT] = 0;
        if (wp == VK_UP || wp == 'W') g_world.key[PRLP2D_KEY_UP] = 0;
        if (wp == VK_DOWN || wp == 'S') g_world.key[PRLP2D_KEY_DOWN] = 0;
        if (wp == VK_SPACE) g_world.key[PRLP2D_KEY_ACT] = 0;
        return 0;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            prlp2d_win_present(hdc);
            EndPaint(hwnd, &ps);
        }
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmd, int show)
{
    WNDCLASSA wc;
    MSG msg;
    DWORD last, now;
    (void)hPrev; (void)cmd;
    prlp2d_world_init();
    prlp2d_load_rpy("game/main.rpy");
    memset(&g_bmi, 0, sizeof(g_bmi));
    g_bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    g_bmi.bmiHeader.biWidth = PRLP2D_W;
    g_bmi.bmiHeader.biHeight = -PRLP2D_H;
    g_bmi.bmiHeader.biPlanes = 1;
    g_bmi.bmiHeader.biBitCount = 32;
    g_bmi.bmiHeader.biCompression = BI_RGB;
    memset(&wc, 0, sizeof(wc));
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = prlp2d_wndproc;
    wc.hInstance = hInst;
    wc.lpszClassName = "PinkRoseLittlePixel2DEngine_WIN32";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassA(&wc);
    g_hwnd = CreateWindowA("PinkRoseLittlePixel2DEngine_WIN32", "PinkRoseLittlePixel2DEngine Runner - RPY + DDSL2 + FPI", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, PRLP2D_W * 2 + 16, PRLP2D_H * 2 + 39, NULL, NULL, hInst, NULL);
    ShowWindow(g_hwnd, show);
    last = GetTickCount();
    while (g_world.running) {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) g_world.running = 0;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        now = GetTickCount();
        if (now - last >= 16) {
            last = now;
            prlp2d_update();
            prlp2d_render();
            InvalidateRect(g_hwnd, NULL, FALSE);
        } else {
            Sleep(1);
        }
    }
    return 0;
}
#endif
