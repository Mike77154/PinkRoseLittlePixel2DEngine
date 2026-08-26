#include <stdio.h>
#include "../src/prlp2d_camera_follow89.h"
int main(void) {
    PRLP2DCameraFollow89 c;
    int x = 0, y = 0;
    const char *src = "camera side_follow\n target active_player\n viewport 320 180\n deadzone 80 48\n lookahead 48 0\n snap_pixels 1\nend\n";
    if (!prlp2dcf89_load_text(&c, src)) return 1;
    prlp2dcf89_step(&c, 260, 160, 1, 320, 180, &x, &y);
    if (x <= 0 || y <= 0) return 2;
    printf("camera_follow PASS cam=%d,%d viewport=%dx%d\n", x, y, c.viewport_w, c.viewport_h);
    return 0;
}
