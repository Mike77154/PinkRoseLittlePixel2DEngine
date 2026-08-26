#include <assert.h>
#include <string.h>
#include "primitiveverbs89.h"
int main(void){assert(pv89_resolve("rect")==P2D89_SHAPE_RECTANGLE);assert(pv89_resolve("circle")==P2D89_SHAPE_CIRCLE);assert(pv89_resolve("estrella_15_picos")==P2D89_SHAPE_STAR_15);assert(pv89_resolve("gizmo_rotate")==P2D89_SHAPE_GIZMO_ROTATE);assert(strcmp(pv89_canonical_name("rect"),"rectangle")==0);assert(!pv89_is_figure("not_a_shape"));return 0;}
