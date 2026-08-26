#include "prlp2d_display_stack89.h"
#include <string.h>

void prlp2d_display89_init(PRLP2DDisplayStack89 *d)
{
    if (!d) return;
    memset(d, 0, sizeof(*d));
    gwc89_defaults(&d->window);
    gvc89_defaults(&d->video);
    gpss89_defaults(&d->gameplay);
    (void)gwc89_set_client_size(&d->window, 960, 540);
    (void)gwc89_set_title(&d->window, "PinkRoseLittlePixel2DEngine v6.39 HOWLUND WINDOW CUTOVER");
    (void)gvc89_set_resolution(&d->video, 640, 360);
    (void)gvc89_set_output_size(&d->video, 960, 540);
    (void)gvc89_set_scale_mode(&d->video, GVC89_SCALE_FIT, 1);
    (void)gvc89_set_filter(&d->video, GVC89_FILTER_NEAREST);
    (void)gpss89_set_camera_draw_size(&d->gameplay, 640, 360);
    (void)gpss89_set_scene_screen_size(&d->gameplay, 640, 360);
    d->ready = 1;
}

void prlp2d_display89_set_window_provider(PRLP2DDisplayStack89 *d, const gwc89_provider *p)
{
    if (!d) return;
    gwc89_set_provider(&d->window, p);
}

void prlp2d_display89_set_video_provider(PRLP2DDisplayStack89 *d, const gvc89_provider *p)
{
    if (!d) return;
    gvc89_set_provider(&d->video, p);
}

void prlp2d_display89_set_gameplay_provider(PRLP2DDisplayStack89 *d, const gpss89_provider *p)
{
    if (!d) return;
    gpss89_set_provider(&d->gameplay, p);
}

int prlp2d_display89_load_general_config(PRLP2DDisplayStack89 *d, const char *text)
{
    int a;
    int b;
    if (!d || !text) return 0;
    a = gwc89_load_text(&d->window, text);
    b = gvc89_load_text(&d->video, text);
    return a && b;
}

static int prlp2d_display89_needs_pair(const char *name)
{
    if (!name) return 0;
    return strcmp(name, "window") == 0 ||
           strcmp(name, "window_size") == 0 ||
           strcmp(name, "window_position") == 0 ||
           strcmp(name, "video_resolution") == 0 ||
           strcmp(name, "video_output_size") == 0 ||
           strcmp(name, "camera_size_draw") == 0 ||
           strcmp(name, "scene_screen_size") == 0 ||
           strcmp(name, "camera_screen_pos") == 0;
}

static int prlp2d_display89_split_pair(const char *text, char *a, int acap, char *b, int bcap)
{
    int i;
    int ai;
    int bi;
    char c;
    if (!text || !a || !b || acap < 2 || bcap < 2) return 0;
    i = 0;
    if (text[0] == '+' || text[0] == '-') i = 1;
    while (text[i] != '\0') {
        c = text[i];
        if (c == 'x' || c == 'X' || c == ',' || c == ':') break;
        ++i;
    }
    if (text[i] == '\0') return 0;
    ai = 0;
    while (ai < i && ai + 1 < acap) { a[ai] = text[ai]; ++ai; }
    a[ai] = '\0';
    ++i;
    bi = 0;
    while (text[i] != '\0' && bi + 1 < bcap) { b[bi++] = text[i++]; }
    b[bi] = '\0';
    return a[0] != '\0' && b[0] != '\0';
}

int prlp2d_display89_action(PRLP2DDisplayStack89 *d, const char *name, const char **argv, int argc)
{
    int r;
    const char *local_argv[2];
    char pair_a[64];
    char pair_b[64];
    if (!d || !name) return -1;
    if (argc == 1 && argv && argv[0] && prlp2d_display89_needs_pair(name) &&
        prlp2d_display89_split_pair(argv[0], pair_a, (int)sizeof(pair_a), pair_b, (int)sizeof(pair_b))) {
        local_argv[0] = pair_a;
        local_argv[1] = pair_b;
        argv = local_argv;
        argc = 2;
    }
    r = gwvrb89_perform(&d->window, name, argv, argc);
    if (r != GWVRB89_UNHANDLED) return r;
    r = gvvrb89_perform(&d->video, name, argv, argc);
    if (r != GVVRB89_UNHANDLED) return r;
    r = gmplyss89_perform(&d->gameplay, name, argv, argc);
    if (r != GMPLYSS89_UNHANDLED) return r;
    return 0;
}

int prlp2d_display89_condition(const PRLP2DDisplayStack89 *d, const char *name, int *out_truth)
{
    int r;
    if (!d || !name || !out_truth) return -1;
    r = gwvrb89_query(&d->window, name, out_truth);
    if (r != GWVRB89_UNHANDLED) return r;
    r = gvvrb89_query(&d->video, name, out_truth);
    if (r != GVVRB89_UNHANDLED) return r;
    r = gmplyss89_query(&d->gameplay, name, out_truth);
    if (r != GMPLYSS89_UNHANDLED) return r;
    return 0;
}
