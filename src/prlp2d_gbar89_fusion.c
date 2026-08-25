#include "prlp2d_gbar89_fusion.h"

int prlp2d_gbar89_fusion_init_pair(GBar89_Meter *industrial,
                               GBar89V4_Meter *visual)
{
    if (industrial == 0 || visual == 0) return 0;
    gbar89_init(industrial);
    gbar89_set_rect(industrial, 0, 0, 128, 16);
    gbar89_set_range(industrial, 0L, 100L);
    gbar89_set_value(industrial, 75L);

    gbar89v4_init(visual);
    gbar89v4_set_rect(visual, 0, 0, 128, 128);
    gbar89v4_set_range(visual, 0L, 100L);
    gbar89v4_set_value(visual, 75L);
    gbar89v4_set_radial(visual, -90, 270, 48, 64);
    visual->style.fx_flags |= (unsigned long)(GBAR89V4_FX_OUTER_OUTLINE |
                                               GBAR89V4_FX_GLOSS |
                                               GBAR89V4_FX_DROP_SHADOW);
    return industrial->max_value == 100L && visual->max_value == 100L;
}

int prlp2d_gbar89_fusion_probe(void)
{
    GBar89_Meter industrial;
    GBar89V4_Meter visual;
    return prlp2d_gbar89_fusion_init_pair(&industrial, &visual);
}
