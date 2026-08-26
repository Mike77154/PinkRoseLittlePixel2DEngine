#include "primitiveverbs89.h"
#include <string.h>
typedef struct PV89_Alias_s{const char *from;const char *to;}PV89_Alias;
static const PV89_Alias pv89_aliases[]={
 {"rect","rectangle"},{"rounded_rect","rounded_rectangle"},{"round_rect","rounded_rectangle"},
 {"square","square"},{"circle","circle"},{"ellipse","ellipse"},{"oval","oval"},
 {"arc","arc"},{"line","line"},{"point","point"},{"pixel","pixel"},
 {"diamond","diamond"},{"rhombus","rhombus"},{"triangle","triangle_equilateral"},
 {"crosshair","crosshair"},{"arrow","arrow_right"},{"star","star_5"},
 {0,0}};
static const char *pv89_alias(const char *n){int i;if(!n)return 0;for(i=0;pv89_aliases[i].from;++i)if(strcmp(n,pv89_aliases[i].from)==0)return pv89_aliases[i].to;return n;}
P2D89_ShapeId pv89_resolve(const char *figure_name){const char*n;P2D89_ShapeId id;if(!figure_name)return P2D89_SHAPE_COUNT;n=pv89_alias(figure_name);id=p2d89_find_shape(n);return id;}
const char *pv89_canonical_name(const char *figure_name){P2D89_ShapeId id=pv89_resolve(figure_name);if(id>=P2D89_SHAPE_COUNT)return 0;return p2d89_shape_name(id);}
int pv89_is_figure(const char *figure_name){return pv89_resolve(figure_name)<P2D89_SHAPE_COUNT;}
