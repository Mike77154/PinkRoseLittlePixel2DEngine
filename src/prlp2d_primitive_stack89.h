#ifndef PRLP2D_PRIMITIVE_STACK89_H
#define PRLP2D_PRIMITIVE_STACK89_H
#include "droverb89.h"
#include "primitive2d_bridge89.h"
#include "primitiveverbs89.h"
#include "spriteverbs89.h"
#include "prlp2d_upgrade_pack_bridge.h"
int prlp2d_primitive_stack_init(const PRLP2DUP_DrawApi *draw, SpriteVerbs89 *sprite_verbs);
void prlp2d_primitive_stack_shutdown(void);
int prlp2d_primitive_stack_ready(void);
int prlp2d_droverb_execute(const char *macro_name,int argc,const char **argv);
void prlp2d_primitive_stack_flush(void);
int prlp2d_primitive_stack_queue(const char *shape,int x,int y,int w,int h,unsigned long color,int fill,int stroke,int stroke_width);
unsigned int prlp2d_primitive_stack_draw_count(void);
DroVerb89 *prlp2d_droverbs(void);
Primitive2DBridge89 *prlp2d_primitive_bridge(void);
#endif
