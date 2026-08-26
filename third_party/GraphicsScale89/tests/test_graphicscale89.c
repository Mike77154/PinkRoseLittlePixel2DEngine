#include <assert.h>
#include "../include/graphicscale89.h"

int main(void)
{
    GS89_Spec s;
    gs89_s32 w;
    gs89_s32 h;
    gs89_identity(&s);
    assert(gs89_resolve_size(&s, 49, 53, &w, &h) && w == 49 && h == 53);
    assert(gs89_set_factor_ratio(&s, 2, 1, 2, 1));
    assert(gs89_resolve_size(&s, 49, 53, &w, &h) && w == 98 && h == 106);
    assert(gs89_set_percent(&s, 150, 75));
    assert(gs89_resolve_size(&s, 100, 100, &w, &h) && w == 150 && h == 75);
    assert(gs89_set_target(&s, 320, 180));
    assert(gs89_resolve_size(&s, 49, 53, &w, &h) && w == 320 && h == 180);
    assert(gs89_scale_y(&s, 49, 53, 50) == 170);
    return 0;
}
