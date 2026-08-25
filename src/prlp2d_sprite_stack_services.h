#ifndef PRLP2D_SPRITE_STACK_SERVICES_H
#define PRLP2D_SPRITE_STACK_SERVICES_H
#include "spriteasset89.h"
#include "spriteverbs89.h"
#include "assetroute89.h"
#include "spriteverbs_microbridge89.h"
int prlp2d_sprite_stack_init(const char *game_root);
void prlp2d_sprite_stack_shutdown(void);
void prlp2d_sprite_stack_tick(unsigned int delta_ms);
void prlp2d_sprite_stack_render_free(void);
int prlp2d_sprite_stack_ready(void);
int prlp2d_sprite_stack_execute(const char *target, const char *verb, const char *argument);
int prlp2d_sprite_stack_import_aseprite_memory(const char *asset_name,
                                           const char *sheet_override,
                                           const char *json,
                                           unsigned int json_size);
SpriteAsset89 *prlp2d_sprite_assets(void);
SpriteVerbs89 *prlp2d_sprite_verbs(void);
AssetRoute89 *prlp2d_asset_routes(void);
SpriteVerbsMicroBridge89 *prlp2d_sprite_microbridge(void);
void prlp2d_sprite_stack_set_render_provider(const SA89_RenderProvider *provider);
int prlp2d_sprite_stack_resolve_asset(const char *request, sa89_id *out_asset_id);
#endif
