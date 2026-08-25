#ifndef PRLP2D_CAMERA_FOLLOW89_H
#define PRLP2D_CAMERA_FOLLOW89_H

typedef struct PRLP2DCameraFollow89 {
    int enabled;
    int target_active_player;
    int deadzone_x;
    int deadzone_y;
    int lookahead_x;
    int lookahead_y;
    int snap_pixels;
    int viewport_w;
    int viewport_h;
    char name[64];
} PRLP2DCameraFollow89;

void prlp2dcf89_defaults(PRLP2DCameraFollow89 *c);
int prlp2dcf89_load_text(PRLP2DCameraFollow89 *c, const char *text);
void prlp2dcf89_step(const PRLP2DCameraFollow89 *c,
                 int target_x, int target_y, int facing,
                 int camera_w, int camera_h,
                 int *io_camera_x, int *io_camera_y);

#endif
