#include <stdio.h>
#include <string.h>

#include "prlp2d_howlund_window89.h"

typedef struct FakeWindow {
    int alive;
    int w;
    int h;
    int x;
    int y;
    int visible;
    int resizable;
    int decorated;
    int topmost;
    int fullscreen;
    char title[64];
} FakeWindow;

static FakeWindow g_fake;

static void copy_text(char *dst, int cap, const char *src)
{
    int i;
    if (!dst || cap <= 0) return;
    i = 0;
    if (src) while (i + 1 < cap && src[i]) { dst[i] = src[i]; ++i; }
    dst[i] = '\0';
}

static int fb_init(void *u) { (void)u; memset(&g_fake, 0, sizeof(g_fake)); return 0; }
static void fb_shutdown(void *u) { (void)u; }
static void *fb_create(void *u, const char *title, int w, int h, int *ow, int *oh)
{
    (void)u;
    g_fake.alive = 1; g_fake.w = w; g_fake.h = h; g_fake.visible = 1;
    g_fake.resizable = 1; g_fake.decorated = 1;
    copy_text(g_fake.title, (int)sizeof(g_fake.title), title);
    if (ow) *ow = w;
    if (oh) *oh = h;
    return &g_fake;
}
static void fb_destroy(void *u, void *p) { (void)u; (void)p; g_fake.alive = 0; }
static int fb_set_size(void *u, void *p, int w, int h) { (void)u; (void)p; g_fake.w=w; g_fake.h=h; return 0; }
static int fb_get_size(void *u, void *p, int *w, int *h) { (void)u; (void)p; *w=g_fake.w; *h=g_fake.h; return 0; }
static int fb_full(void *u, void *p, int v) { (void)u; (void)p; g_fake.fullscreen=v; return 0; }
static int fb_show(void *u, void *p, int v) { (void)u; (void)p; g_fake.visible=v; return 0; }
static int fb_title(void *u, void *p, const char *v) { (void)u; (void)p; copy_text(g_fake.title,(int)sizeof(g_fake.title),v); return 0; }
static int fb_pos(void *u, void *p, int x, int y) { (void)u; (void)p; g_fake.x=x; g_fake.y=y; return 0; }
static int fb_bool_resizable(void *u, void *p, int v) { (void)u; (void)p; g_fake.resizable=v; return 0; }
static int fb_bool_decorated(void *u, void *p, int v) { (void)u; (void)p; g_fake.decorated=v; return 0; }
static int fb_bool_topmost(void *u, void *p, int v) { (void)u; (void)p; g_fake.topmost=v; return 0; }
static void *fb_native(void *u, void *p) { (void)u; return p; }

int main(void)
{
    HOWM89_BackendVTable b;
    PRLP2DHowlundWindow89 h;
    gwc89_provider p;
    gwc89_state w;
    int cw;
    int ch;
    memset(&b, 0, sizeof(b));
    b.init=fb_init; b.shutdown=fb_shutdown; b.create_window=fb_create; b.destroy_window=fb_destroy;
    b.set_window_size=fb_set_size; b.get_window_size=fb_get_size; b.set_fullscreen=fb_full;
    b.get_native_handle=fb_native; b.show_window=fb_show; b.set_title=fb_title; b.set_position=fb_pos;
    b.set_resizable=fb_bool_resizable; b.set_decorated=fb_bool_decorated; b.set_topmost=fb_bool_topmost;
    if (howm89_register_backend(&b, 0) != HOWM89_OK) return 10;
    if (howm89_library_init() != HOWM89_OK) return 11;
    prlp2d_howlund89_init(&h);
    prlp2d_howlund89_make_provider(&h, &p);
    gwc89_defaults(&w);
    gwc89_set_provider(&w, &p);
    if (!gwc89_set_client_size(&w, 800, 450)) return 20;
    if (!gwc89_set_title(&w, "Howlund test")) return 21;
    if (!gwc89_create(&w)) return 22;
    if (!g_fake.alive || g_fake.w != 800 || g_fake.h != 450) return 23;
    if (strcmp(g_fake.title, "Howlund test") != 0) return 24;
    if (prlp2d_howlund89_native_handle(&h) != &g_fake) return 25;
    if (!gwc89_set_client_size(&w, 640, 360) || !gwc89_apply(&w)) return 30;
    if (g_fake.w != 640 || g_fake.h != 360) return 31;
    if (!gwc89_set_play_mode(&w, GWC89_MODE_BORDERLESS_FULLSCREEN) || !gwc89_apply(&w)) return 32;
    if (!g_fake.fullscreen || g_fake.decorated) return 33;
    if (!gwc89_refresh(&w)) return 34;
    cw=w.observed_client_width; ch=w.observed_client_height;
    if (cw != 640 || ch != 360) return 35;
    if (!gwc89_destroy(&w) || g_fake.alive) return 40;
    howm89_library_shutdown();
    if (howm89_unregister_backend() != HOWM89_OK) return 41;
    puts("G2 Howlund/GenWin bridge: PASS");
    return 0;
}
