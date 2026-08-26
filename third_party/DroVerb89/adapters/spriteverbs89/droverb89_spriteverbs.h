#ifndef DROVERB89_SPRITEVERBS_H
#define DROVERB89_SPRITEVERBS_H
#include "droverb89.h"
#include "spriteverbs89.h"
typedef struct DRO89_SpriteAdapter_s{SpriteVerbs89 *verbs;const char *default_target;}DRO89_SpriteAdapter;
void dro89_sprite_init(DRO89_SpriteAdapter *a,SpriteVerbs89 *verbs,const char *default_target);
int dro89_sprite_provider(void *user,const DRO89_Call *call);
#endif
