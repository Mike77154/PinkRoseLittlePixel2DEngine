#include <assert.h>
#include "droverb89.h"
typedef struct T{int show;int draw;}T;
static int p(void*u,const DRO89_Call*c){T*t=(T*)u;if(c->macro_id==DRO89_MACRO_SHOW){t->show++;return DRO89_PROVIDER_HANDLED;}if(c->macro_id==DRO89_MACRO_DRAW){t->draw++;return DRO89_PROVIDER_HANDLED;}return DRO89_PROVIDER_DECLINE;}
int main(void){DroVerb89 d;T t={0,0};const char*a[]={"circle"};dro89_init(&d);assert(dro89_register_provider(&d,"show",10,p,&t));assert(dro89_register_provider(&d,"draw",10,p,&t));assert(dro89_execute(&d,"draw",1,a));assert(t.draw==1);assert(dro89_execute(&d,"show",1,a));assert(t.show==1);return 0;}
