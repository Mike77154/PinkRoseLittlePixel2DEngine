#ifndef SPRITEVERBS_MICROBRIDGE89_H
#define SPRITEVERBS_MICROBRIDGE89_H

#include "spriteverbs89.h"
#include "staticsprite89.h"
#include "imagesequencer89.h"
#include "renlist89.h"
#include "tilecell89.h"
#include "gmspritestrip89.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SVMB89_VERSION_MAJOR 0
#define SVMB89_VERSION_MINOR 1
#define SVMB89_VERSION_PATCH 0

#ifndef SVMB89_MAX_ENTRIES
#define SVMB89_MAX_ENTRIES 256
#endif
#ifndef SVMB89_NAME_CAP
#define SVMB89_NAME_CAP SA89_NAME_CAP
#endif
#ifndef SVMB89_PATH_CAP
#define SVMB89_PATH_CAP SA89_PATH_CAP
#endif

#define SVMB89_KIND_NONE        0
#define SVMB89_KIND_STATIC      1
#define SVMB89_KIND_IMAGESEQ    2
#define SVMB89_KIND_RENLIST     3
#define SVMB89_KIND_TILESTRIP   4
#define SVMB89_KIND_GMSTRIP     5

#define SVMB89_ERR_NONE       0
#define SVMB89_ERR_ARGUMENT   1
#define SVMB89_ERR_CAPACITY   2
#define SVMB89_ERR_SOURCE     3
#define SVMB89_ERR_MATERIALIZE 4

typedef int (*svmb89_resolve_request_fn)(void *user,
                                          const char *request,
                                          char *out_path,
                                          unsigned int out_cap);

typedef struct SVMB89_RequestProvider_s {
    svmb89_resolve_request_fn resolve;
    void *user;
} SVMB89_RequestProvider;

typedef struct SVMB89_Entry_s {
    char asset_name[SVMB89_NAME_CAP];
    char clip_name[SVMB89_NAME_CAP];
    char path[SVMB89_PATH_CAP];
    const void *source;
    unsigned int a;
    unsigned int b;
    unsigned int c;
    unsigned int d;
    int x;
    int y;
    unsigned int duration_ms;
    unsigned char loop_mode;
    unsigned char kind;
    unsigned char used;
} SVMB89_Entry;

typedef struct SpriteVerbsMicroBridge89_s {
    SpriteVerbs89 *verbs;
    SpriteAsset89 *assets;
    SVMB89_Entry entries[SVMB89_MAX_ENTRIES];
    unsigned short entry_count;
    SVMB89_RequestProvider requests;
    sv89_lazy_asset_fn fallback_lazy;
    void *fallback_lazy_user;
    int installed;
    int last_error;
} SpriteVerbsMicroBridge89;

void svmb89_init(SpriteVerbsMicroBridge89 *bridge,
                 SpriteVerbs89 *verbs,
                 SpriteAsset89 *assets);
void svmb89_set_request_provider(SpriteVerbsMicroBridge89 *bridge,
                                 const SVMB89_RequestProvider *provider);
int svmb89_install_lazy_bridge(SpriteVerbsMicroBridge89 *bridge);
void svmb89_uninstall_lazy_bridge(SpriteVerbsMicroBridge89 *bridge);

int svmb89_register_staticsprite(SpriteVerbsMicroBridge89 *bridge,
                                 const char *asset_name,
                                 const char *clip_name,
                                 const SS89_StaticSprite *sprite,
                                 unsigned int duration_ms);
int svmb89_register_imagesequence(SpriteVerbsMicroBridge89 *bridge,
                                  const char *asset_name,
                                  const char *clip_name,
                                  const ImageSequencer89 *seqs,
                                  is89_id sequence_id);
int svmb89_register_renlist_animation(SpriteVerbsMicroBridge89 *bridge,
                                      const RenList89 *doc,
                                      rl89_id animation_id);
int svmb89_register_renlist_all(SpriteVerbsMicroBridge89 *bridge,
                                const RenList89 *doc);
int svmb89_register_tile_strip(SpriteVerbsMicroBridge89 *bridge,
                               const char *asset_name,
                               const char *clip_name,
                               const TileCell89 *tiles,
                               tc89_id atlas_id,
                               tc89_u32 start_x,
                               tc89_u32 start_y,
                               int step_x,
                               int step_y,
                               tc89_u32 count,
                               tc89_u32 duration_ms,
                               int loop_mode);
int svmb89_register_gmstrip(SpriteVerbsMicroBridge89 *bridge,
                            const char *asset_name,
                            const char *clip_name,
                            const char *path,
                            gmss89_id frame_count,
                            gmss89_u32 duration_ms,
                            int loop_mode);
int svmb89_register_gmstrip_auto(SpriteVerbsMicroBridge89 *bridge,
                                 const char *path,
                                 const char *clip_name,
                                 gmss89_u32 duration_ms,
                                 int loop_mode);

int svmb89_materialize_asset(SpriteVerbsMicroBridge89 *bridge,
                             const char *asset_name,
                             sa89_id *out_asset_id);
int svmb89_lazy_asset(void *user,
                      SpriteAsset89 *assets,
                      const char *logical_name,
                      sa89_id *out_asset_id);
const char *svmb89_error_string(int code);

#ifdef __cplusplus
}
#endif

#endif
