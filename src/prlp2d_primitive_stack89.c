#include "prlp2d_primitive_stack89.h"
#include "droverb89_primitive.h"
#include "droverb89_spriteverbs.h"
#include <string.h>
#include <stdlib.h>

#define PRLP2DP89_QUEUE_CAP 128
#define PRLP2DP89_NAME_CAP 64
typedef struct PRLP2DP89_Item_s{char shape[PRLP2DP89_NAME_CAP];P2DB89_Transform t;P2DB89_Style s;unsigned char used;}PRLP2DP89_Item;
static Primitive2DBridge89 prlp2dp_bridge;
static DroVerb89 prlp2dp_dro;
static DRO89_PrimitiveAdapter prlp2dp_prim_adapter;
static DRO89_SpriteAdapter prlp2dp_sprite_adapter;
static PRLP2DUP_DrawApi prlp2dp_draw;
static PRLP2DP89_Item prlp2dp_q[PRLP2DP89_QUEUE_CAP];
static unsigned int prlp2dp_qcount;
static unsigned int prlp2dp_draw_count;
static int prlp2dp_ready;

static int prlp2dp_point(void *u,int x,int y,unsigned long c,int size){const PRLP2DUP_DrawApi*d=(const PRLP2DUP_DrawApi*)u;int s=size>0?size:1;if(!d)return P2DB89_PROVIDER_ERROR;if(d->draw_rect){d->draw_rect(d->user,x-s/2,y-s/2,s,s,c);return P2DB89_PROVIDER_HANDLED;}return P2DB89_PROVIDER_DECLINE;}
static int prlp2dp_line(void *u,int x1,int y1,int x2,int y2,unsigned long c,int width){const PRLP2DUP_DrawApi*d=(const PRLP2DUP_DrawApi*)u;int i,w=width>0?width:1;if(!d||!d->draw_line)return P2DB89_PROVIDER_DECLINE;for(i=0;i<w;++i)d->draw_line(d->user,x1,y1+i,x2,y2+i,c);return P2DB89_PROVIDER_HANDLED;}
static int prlp2dp_span(void *u,int y,int x1,int x2,unsigned long c){const PRLP2DUP_DrawApi*d=(const PRLP2DUP_DrawApi*)u;int t;if(x2<x1){t=x1;x1=x2;x2=t;}if(!d)return P2DB89_PROVIDER_ERROR;if(d->draw_rect){d->draw_rect(d->user,x1,y,x2-x1+1,1,c);return P2DB89_PROVIDER_HANDLED;}if(d->draw_line){d->draw_line(d->user,x1,y,x2,y,c);return P2DB89_PROVIDER_HANDLED;}return P2DB89_PROVIDER_DECLINE;}

static int prlp2dp_draw_macro(void *user,const DRO89_Call *call){P2DB89_Style s;int x,y,w,h,sw;unsigned long color;const char*shape;(void)user;if(!call||call->macro_id!=DRO89_MACRO_DRAW||call->argc<1)return DRO89_PROVIDER_DECLINE;shape=call->argv[0];x=0;y=0;w=32;h=32;color=0xFFFFFFUL;s.fill=1U;s.stroke=0U;s.stroke_width=1;if(call->argc>=5){x=atoi(call->argv[1]);y=atoi(call->argv[2]);w=atoi(call->argv[3]);h=atoi(call->argv[4]);}if(call->argc>=6){const char*p=call->argv[5];color=0UL;if(*p=='#')++p;while(*p){int d;if(*p>='0'&&*p<='9')d=*p-'0';else if(*p>='a'&&*p<='f')d=10+*p-'a';else if(*p>='A'&&*p<='F')d=10+*p-'A';else break;color=(color<<4)|(unsigned long)d;++p;}}if(call->argc>=7){if(strcmp(call->argv[6],"stroke")==0){s.fill=0U;s.stroke=1U;}else if(strcmp(call->argv[6],"both")==0){s.fill=1U;s.stroke=1U;}}sw=call->argc>=8?atoi(call->argv[7]):1;return prlp2d_primitive_stack_queue(shape,x,y,w,h,color,s.fill,s.stroke,sw)?DRO89_PROVIDER_HANDLED:DRO89_PROVIDER_ERROR;}
static int prlp2dp_show_macro(void *user,const DRO89_Call *call){DRO89_SpriteAdapter*a=(DRO89_SpriteAdapter*)user;return dro89_sprite_provider(a,call);}
int prlp2d_primitive_stack_init(const PRLP2DUP_DrawApi *draw,SpriteVerbs89 *sprite_verbs){P2DB89_DrawProvider p;if(!draw)return 0;memset(&prlp2dp_draw,0,sizeof(prlp2dp_draw));prlp2dp_draw=*draw;p2db89_init(&prlp2dp_bridge);p.draw_point=prlp2dp_point;p.draw_line=prlp2dp_line;p.fill_span=prlp2dp_span;p.user=&prlp2dp_draw;p2db89_set_provider(&prlp2dp_bridge,&p);dro89_init(&prlp2dp_dro);dro89_primitive_init(&prlp2dp_prim_adapter,&prlp2dp_bridge);dro89_sprite_init(&prlp2dp_sprite_adapter,sprite_verbs,"show");if(!dro89_register_provider(&prlp2dp_dro,"draw",100,prlp2dp_draw_macro,0))return 0;if(sprite_verbs&&!dro89_register_provider(&prlp2dp_dro,"show",100,prlp2dp_show_macro,&prlp2dp_sprite_adapter))return 0;prlp2dp_qcount=0U;prlp2dp_draw_count=0U;prlp2dp_ready=1;return 1;}
void prlp2d_primitive_stack_shutdown(void){prlp2dp_ready=0;prlp2dp_qcount=0U;}
int prlp2d_primitive_stack_ready(void){return prlp2dp_ready;}
DroVerb89 *prlp2d_droverbs(void){return &prlp2dp_dro;}Primitive2DBridge89 *prlp2d_primitive_bridge(void){return &prlp2dp_bridge;}
int prlp2d_droverb_execute(const char *m,int argc,const char **argv){if(!prlp2dp_ready)return 0;return dro89_execute(&prlp2dp_dro,m,argc,argv);}
int prlp2d_primitive_stack_queue(const char *shape,int x,int y,int w,int h,unsigned long color,int fill,int stroke,int stroke_width){PRLP2DP89_Item*q;unsigned int i;if(!prlp2dp_ready||!shape||!pv89_is_figure(shape)||prlp2dp_qcount>=PRLP2DP89_QUEUE_CAP)return 0;q=&prlp2dp_q[prlp2dp_qcount++];memset(q,0,sizeof(*q));for(i=0U;shape[i]&&i+1U<PRLP2DP89_NAME_CAP;++i)q->shape[i]=shape[i];q->shape[i]='\0';q->t.x=x;q->t.y=y;q->t.width=w;q->t.height=h;q->t.rotation_turn=0U;q->s.color=color;q->s.fill=fill?1U:0U;q->s.stroke=stroke?1U:0U;q->s.stroke_width=stroke_width>0?stroke_width:1;q->used=1U;return 1;}
void prlp2d_primitive_stack_flush(void){unsigned int i;if(!prlp2dp_ready)return;for(i=0U;i<prlp2dp_qcount;++i){if(prlp2dp_q[i].used&&p2db89_draw_name(&prlp2dp_bridge,prlp2dp_q[i].shape,&prlp2dp_q[i].t,&prlp2dp_q[i].s))prlp2dp_draw_count++;}prlp2dp_qcount=0U;}
unsigned int prlp2d_primitive_stack_draw_count(void){return prlp2dp_draw_count;}
