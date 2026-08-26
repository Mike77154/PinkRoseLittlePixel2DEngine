#include "../include/graphicscale89.h"
int main(void)
{
    GS89_Spec animation_scale;
    gs89_s32 frame_w;
    gs89_s32 frame_h;
    gs89_set_percent(&animation_scale, 200, 200);
    (void)gs89_resolve_size(&animation_scale, 49, 53, &frame_w, &frame_h);
    return frame_w == 98 && frame_h == 106 ? 0 : 1;
}
