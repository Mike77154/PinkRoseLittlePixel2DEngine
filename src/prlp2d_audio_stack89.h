#ifndef PRLP2D_AUDIO_STACK89_H
#define PRLP2D_AUDIO_STACK89_H

#include "goldie_audio89.h"
#include "assetroute89.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PRLP2DA89_VERSION_MAJOR 0
#define PRLP2DA89_VERSION_MINOR 1
#define PRLP2DA89_VERSION_PATCH 0

#define PRLP2DA89_BUS_MASTER   0
#define PRLP2DA89_BUS_DIALOGUE 1
#define PRLP2DA89_BUS_SFX      2
#define PRLP2DA89_BUS_WEAPONS  3
#define PRLP2DA89_BUS_UI       4
#define PRLP2DA89_BUS_AMBIENCE 5
#define PRLP2DA89_BUS_AIR      6
#define PRLP2DA89_BUS_BIOFAUNA 7
#define PRLP2DA89_BUS_CROWD    8
#define PRLP2DA89_BUS_MUSIC    9
#define PRLP2DA89_BUS_RHYTHM   10
#define PRLP2DA89_BUS_DRUMS    11
#define PRLP2DA89_BUS_BASS     12
#define PRLP2DA89_BUS_HARMONY  13
#define PRLP2DA89_BUS_COUNT    14

#ifndef PRLP2DA89_MAX_ASSETS
#define PRLP2DA89_MAX_ASSETS 24
#endif
#ifndef PRLP2DA89_PATH_CAP
#define PRLP2DA89_PATH_CAP 320
#endif
#ifndef PRLP2DA89_PCM_POOL_SAMPLES
#define PRLP2DA89_PCM_POOL_SAMPLES 2097152UL
#endif
#ifndef PRLP2DA89_FILE_WORKSPACE_BYTES
#define PRLP2DA89_FILE_WORKSPACE_BYTES 2097152UL
#endif

typedef struct PRLP2DAudioAsset89_s {
    char request[PRLP2DA89_PATH_CAP];
    char path[PRLP2DA89_PATH_CAP];
    goldie_audio89_pcm_view pcm;
    unsigned long sample_offset;
    unsigned long sample_count;
    unsigned char used;
} PRLP2DAudioAsset89;

typedef struct PRLP2DAudioStats89_s {
    unsigned long play_requests;
    unsigned long play_success;
    unsigned long cache_hits;
    unsigned long decode_failures;
    unsigned long services;
} PRLP2DAudioStats89;

typedef struct PRLP2DAudioStack89_s {
    goldie_audio89 audio;
    goldie_audio89_config config;
    goldie_audio89_console_handle buses[PRLP2DA89_BUS_COUNT];
    PRLP2DAudioAsset89 assets[PRLP2DA89_MAX_ASSETS];
    short pcm_pool[PRLP2DA89_PCM_POOL_SAMPLES];
    unsigned char file_workspace[PRLP2DA89_FILE_WORKSPACE_BYTES];
    unsigned long pcm_used;
    unsigned int asset_count;
    int enabled;
    int ready;
    int started;
    int backend_requested;
    int bus_gain_percent[PRLP2DA89_BUS_COUNT];
    char root[PRLP2DA89_PATH_CAP];
    char last_error[256];
    AssetRoute89 *routes;
    PRLP2DAudioStats89 stats;
} PRLP2DAudioStack89;

int prlp2d_audio89_init(const char *game_root, AssetRoute89 *routes, const char *config_text);
void prlp2d_audio89_shutdown(void);
int prlp2d_audio89_ready(void);
PRLP2DAudioStack89 *prlp2d_audio89_state(void);
int prlp2d_audio89_load_config_text(const char *config_text);
int prlp2d_audio89_play(const char *request, const char *bus_name, int loop);
int prlp2d_audio89_play_bus(const char *request, int bus_id, int loop);
int prlp2d_audio89_stop_all(void);
int prlp2d_audio89_pause(void);
int prlp2d_audio89_resume(void);
void prlp2d_audio89_service(unsigned int frames);
int prlp2d_audio89_bus_from_name(const char *name);
const char *prlp2d_audio89_bus_name(int bus_id);
int prlp2d_audio89_set_bus_gain_percent(int bus_id, int percent);
int prlp2d_audio89_set_bus_mute(int bus_id, int mute_on);
void prlp2d_audio89_get_stats(PRLP2DAudioStats89 *out_stats);

#ifdef __cplusplus
}
#endif
#endif
