#include "prlp2d_camera_follow89.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

static void prlp2dcf89_copy(char *dst, int cap, const char *src)
{
    int i;
    if (!dst || cap <= 0) return;
    i = 0;
    if (src) while (src[i] && i + 1 < cap) { dst[i] = src[i]; ++i; }
    dst[i] = '\0';
}
static char *prlp2dcf89_trim(char *s)
{
    char *e;
    while (s && *s && isspace((unsigned char)*s)) ++s;
    if (!s) return s;
    e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) --e;
    *e = '\0';
    return s;
}
void prlp2dcf89_defaults(PRLP2DCameraFollow89 *c)
{
    if (!c) return;
    memset(c, 0, sizeof(*c));
    c->deadzone_x = 80;
    c->deadzone_y = 48;
    c->lookahead_x = 48;
    c->lookahead_y = 0;
    c->snap_pixels = 1;
    c->viewport_w = 0;
    c->viewport_h = 0;
    c->target_active_player = 1;
    prlp2dcf89_copy(c->name, (int)sizeof(c->name), "side_follow");
}
int prlp2dcf89_load_text(PRLP2DCameraFollow89 *c, const char *text)
{
    char buf[4096];
    char *line;
    int in_camera;
    if (!c || !text) return 0;
    prlp2dcf89_defaults(c);
    prlp2dcf89_copy(buf, (int)sizeof(buf), text);
    in_camera = 0;
    line = strtok(buf, "\r\n");
    while (line) {
        char *s;
        char key[64];
        char a[64];
        char b[64];
        int n;
        s = prlp2dcf89_trim(line);
        if (*s == '\0' || *s == '#') { line = strtok(NULL, "\r\n"); continue; }
        key[0] = a[0] = b[0] = '\0';
        n = sscanf(s, "%63s %63s %63s", key, a, b);
        if (n >= 2 && strcmp(key, "camera") == 0) { in_camera = 1; c->enabled = 1; prlp2dcf89_copy(c->name, (int)sizeof(c->name), a); }
        else if (in_camera && strcmp(key, "end") == 0) in_camera = 0;
        else if (in_camera && n >= 2 && strcmp(key, "target") == 0) c->target_active_player = strcmp(a, "active_player") == 0;
        else if (in_camera && n >= 3 && strcmp(key, "deadzone") == 0) { c->deadzone_x = atoi(a); c->deadzone_y = atoi(b); }
        else if (in_camera && n >= 3 && strcmp(key, "lookahead") == 0) { c->lookahead_x = atoi(a); c->lookahead_y = atoi(b); }
        else if (in_camera && n >= 2 && strcmp(key, "snap_pixels") == 0) { c->snap_pixels = atoi(a); if (c->snap_pixels < 1) c->snap_pixels = 1; }
        else if (in_camera && n >= 3 && (strcmp(key, "viewport") == 0 || strcmp(key, "camera_size") == 0)) { c->viewport_w = atoi(a); c->viewport_h = atoi(b); }
        line = strtok(NULL, "\r\n");
    }
    return c->enabled;
}
void prlp2dcf89_step(const PRLP2DCameraFollow89 *c,
                 int target_x, int target_y, int facing,
                 int camera_w, int camera_h,
                 int *io_camera_x, int *io_camera_y)
{
    int cx;
    int cy;
    int tx;
    int ty;
    int left;
    int right;
    int top;
    int bottom;
    int snap;
    if (!c || !c->enabled || !io_camera_x || !io_camera_y || camera_w <= 0 || camera_h <= 0) return;
    cx = *io_camera_x;
    cy = *io_camera_y;
    tx = target_x + (facing < 0 ? -c->lookahead_x : c->lookahead_x);
    ty = target_y + c->lookahead_y;
    left = cx + camera_w / 2 - c->deadzone_x;
    right = cx + camera_w / 2 + c->deadzone_x;
    top = cy + camera_h / 2 - c->deadzone_y;
    bottom = cy + camera_h / 2 + c->deadzone_y;
    if (tx < left) cx -= left - tx;
    else if (tx > right) cx += tx - right;
    if (ty < top) cy -= top - ty;
    else if (ty > bottom) cy += ty - bottom;
    snap = c->snap_pixels > 0 ? c->snap_pixels : 1;
    if (snap > 1) {
        if (cx >= 0) cx = (cx / snap) * snap; else cx = -(((-cx + snap - 1) / snap) * snap);
        if (cy >= 0) cy = (cy / snap) * snap; else cy = -(((-cy + snap - 1) / snap) * snap);
    }
    *io_camera_x = cx;
    *io_camera_y = cy;
}
