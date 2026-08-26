#ifndef DROVERB89_PRIMITIVE_H
#define DROVERB89_PRIMITIVE_H
#include "droverb89.h"
#include "primitive2d_bridge89.h"
#include "primitiveverbs89.h"
typedef struct DRO89_PrimitiveAdapter_s{Primitive2DBridge89 *bridge;P2DB89_Style default_style;P2DB89_Transform default_transform;}DRO89_PrimitiveAdapter;
void dro89_primitive_init(DRO89_PrimitiveAdapter *a,Primitive2DBridge89 *bridge);
int dro89_primitive_provider(void *user,const DRO89_Call *call);
#endif
