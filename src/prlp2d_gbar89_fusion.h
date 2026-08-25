#ifndef PRLP2D_GBAR89_FUSION_H
#define PRLP2D_GBAR89_FUSION_H

#include "gbar89.h"
#include "gbar89v4.h"

#ifdef __cplusplus
extern "C" {
#endif

int prlp2d_gbar89_fusion_init_pair(GBar89_Meter *industrial,
                               GBar89V4_Meter *visual);
int prlp2d_gbar89_fusion_probe(void);

#ifdef __cplusplus
}
#endif

#endif
