#include <assert.h>
#include "primitive2d_bridge89.h"
typedef struct T{int lines;int spans;int points;}T;
static int pt(void*u,int x,int y,unsigned long c,int s){T*t=(T*)u;(void)x;(void)y;(void)c;(void)s;t->points++;return P2DB89_PROVIDER_HANDLED;}
static int ln(void*u,int x1,int y1,int x2,int y2,unsigned long c,int w){T*t=(T*)u;(void)x1;(void)y1;(void)x2;(void)y2;(void)c;(void)w;t->lines++;return P2DB89_PROVIDER_HANDLED;}
static int sp(void*u,int y,int x1,int x2,unsigned long c){T*t=(T*)u;(void)y;(void)x1;(void)x2;(void)c;t->spans++;return P2DB89_PROVIDER_HANDLED;}
int main(void){Primitive2DBridge89 b;P2DB89_DrawProvider p;P2DB89_Transform tr;P2DB89_Style st;T t={0,0,0};p.draw_point=pt;p.draw_line=ln;p.fill_span=sp;p.user=&t;p2db89_init(&b);p2db89_set_provider(&b,&p);p2db89_transform_defaults(&tr);tr.width=80;tr.height=40;p2db89_style_defaults(&st);assert(p2db89_draw_name(&b,"rectangle",&tr,&st));assert(t.spans>0);st.fill=0U;st.stroke=1U;assert(p2db89_draw_name(&b,"star_15",&tr,&st));assert(t.lines>0);return 0;}
