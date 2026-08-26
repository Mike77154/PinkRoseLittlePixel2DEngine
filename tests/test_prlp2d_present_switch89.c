#include <stdio.h>
#include <string.h>
#include "../src/prlp2d_present_switch89.h"
int main(void) {
    PRLP2DPresent89 p;
    const char *a = "[Video]\nPresentationProvider = gdi\nPresentationHotReload = 1\n";
    const char *b = "[Video]\nPresentationProvider = opengl\nPresentationHotReload = 0\n";
    prlp2dp89_init(&p, "none.ini");
    if (!prlp2dp89_load_config_text(&p, a)) return 1;
    if (p.desired_backend != PRLP2DP89_BACKEND_GDI || !p.hot_reload) return 2;
    if (!prlp2dp89_load_config_text(&p, b)) return 3;
    if (p.desired_backend != PRLP2DP89_BACKEND_OPENGL || p.hot_reload) return 4;
    if (!prlp2dp89_set_render_size(&p, 320, 180)) return 5;
    if (prlp2dp89_buffer(&p) == 0) return 6;
    printf("present_switch PASS desired=%s render=%dx%d\n", p.desired_name, p.render_w, p.render_h);
    return 0;
}
