#include "prlp2d_sprite_stack_services.h"
#include "spriteasset89_imgcc0.h"
#include "spriteverbs89_aseprite.h"
#include "spriteverbs89_assetroute.h"
#include "spriteverbs_microbridge89.h"
#include "gmspritestrip89.h"
#include "assetroute89_posix.h"
#include "assetroute89_win32.h"

#define PRLP2DSA_IMG_OUTPUT_BYTES (8U * 1024U * 1024U)
#define PRLP2DSA_IMG_TEMP_BYTES   (4U * 1024U * 1024U)
#define PRLP2DSA_IMG_FILE_BYTES   (8U * 1024U * 1024U)

typedef union PRLP2DSA_AlignedOutput_u { void *p; unsigned int u; unsigned char b[PRLP2DSA_IMG_OUTPUT_BYTES]; } PRLP2DSA_AlignedOutput;
typedef union PRLP2DSA_AlignedTemp_u { void *p; unsigned int u; unsigned char b[PRLP2DSA_IMG_TEMP_BYTES]; } PRLP2DSA_AlignedTemp;
typedef union PRLP2DSA_AlignedFile_u { void *p; unsigned int u; unsigned char b[PRLP2DSA_IMG_FILE_BYTES]; } PRLP2DSA_AlignedFile;

static SpriteAsset89 prlp2dsa_assets;
static SpriteVerbs89 prlp2dsa_verbs;
static AssetRoute89 prlp2dsa_routes;
static SV89_AssetRouteAdapter prlp2dsa_route_adapter;
static SpriteVerbsMicroBridge89 prlp2dsa_microbridge;
static SA89_Imgcc0Adapter prlp2dsa_imgcc0;
static PRLP2DSA_AlignedOutput prlp2dsa_output;
static PRLP2DSA_AlignedTemp prlp2dsa_temp;
static PRLP2DSA_AlignedFile prlp2dsa_file;
static int prlp2dsa_ready;
static char prlp2dsa_game_root[AR89_PATH_CAP];

static int prlp2dsa_join(char *out, unsigned int cap, const char *a, const char *b)
{
    unsigned int n;
    unsigned int i;
    if (!out || !a || !b || cap == 0U) return 0;
    n = 0U;
    i = 0U;
    while (a[i] && n + 1U < cap) out[n++] = a[i++];
    if (n && out[n - 1U] != '/' && out[n - 1U] != '\\' && n + 1U < cap) out[n++] = '/';
    i = 0U;
    while (b[i] && n + 1U < cap) out[n++] = b[i++];
    out[n] = '\0';
    return b[i] == '\0';
}

static void prlp2dsa_add_existing_root(int kind, const char *root, const char *rel)
{
    char path[AR89_PATH_CAP];
    if (!prlp2dsa_join(path, AR89_PATH_CAP, root, rel)) return;
    if (prlp2dsa_routes.files.exists && prlp2dsa_routes.files.exists(prlp2dsa_routes.files.user, path) == AR89_PROVIDER_FOUND) {
        (void)ar89_add_root(&prlp2dsa_routes, kind, path, 1);
    }
}

static int prlp2dsa_micro_resolve(void *user, const char *request,
                               char *out_path, unsigned int out_cap)
{
    AssetRoute89 *routes;
    routes = (AssetRoute89 *)user;
    if (!routes || !request || !out_path || out_cap == 0U) return 0;
    if (ar89_resolve_request(routes, AR89_KIND_IMAGE, request, out_path, (ar89_u32)out_cap)) return 1;
    if (ar89_resolve_name(routes, AR89_KIND_IMAGE, request, out_path, (ar89_u32)out_cap)) return 1;
    return 0;
}

static void prlp2dsa_register_discovered_gmstrips(void)
{
    ar89_id i;
    for (i = 0U; i < prlp2dsa_routes.entry_count; ++i) {
        AR89_Entry *e;
        char clean[AR89_NAME_CAP];
        ar89_u32 frames;
        e = &prlp2dsa_routes.entries[i];
        if (!e->used || e->kind != AR89_KIND_IMAGE) continue;
        frames = 0U;
        if (!ar89_parse_gamemaker_strip_name(e->path, clean, AR89_NAME_CAP, &frames)) continue;
        if (frames == 0U || frames > 65535U) continue;
        (void)svmb89_register_gmstrip(&prlp2dsa_microbridge,
                                      clean, "default", e->path,
                                      (gmss89_id)frames, 80U,
                                      GMSS89_LOOP_FORWARD);
    }
}

int prlp2d_sprite_stack_init(const char *game_root)
{
    AR89_FileProvider fp;
    SA89_ImageProvider ip;
    if (!game_root || !game_root[0]) return 0;
    {
        unsigned int gi;
        gi = 0U;
        while (game_root[gi] && gi + 1U < AR89_PATH_CAP) { prlp2dsa_game_root[gi] = game_root[gi]; ++gi; }
        prlp2dsa_game_root[gi] = '\0';
    }
    sa89_init(&prlp2dsa_assets);
    sv89_init(&prlp2dsa_verbs, &prlp2dsa_assets);
    ar89_init(&prlp2dsa_routes);
#if defined(_WIN32)
    ar89_win32_make_provider(&fp);
#else
    ar89_posix_make_provider(&fp);
#endif
    ar89_set_file_provider(&prlp2dsa_routes, &fp);
    prlp2dsa_add_existing_root(AR89_KIND_IMAGE, game_root, "images");
    prlp2dsa_add_existing_root(AR89_KIND_IMAGE, game_root, "assets/sprites");
    prlp2dsa_add_existing_root(AR89_KIND_AUDIO, game_root, "audio");
    prlp2dsa_add_existing_root(AR89_KIND_AUDIO, game_root, "assets/audio");
    (void)ar89_scan_roots(&prlp2dsa_routes);
    prlp2dsa_route_adapter.routes = &prlp2dsa_routes;
    prlp2dsa_route_adapter.static_duration_ms = 1000U;
    sv89_set_lazy_asset_provider(&prlp2dsa_verbs, sv89_assetroute_lazy, &prlp2dsa_route_adapter);
    svmb89_init(&prlp2dsa_microbridge, &prlp2dsa_verbs, &prlp2dsa_assets);
    {
        SVMB89_RequestProvider rp;
        rp.resolve = prlp2dsa_micro_resolve;
        rp.user = &prlp2dsa_routes;
        svmb89_set_request_provider(&prlp2dsa_microbridge, &rp);
    }
    prlp2dsa_register_discovered_gmstrips();
    if (!svmb89_install_lazy_bridge(&prlp2dsa_microbridge)) return 0;
    sa89_imgcc0_init(&prlp2dsa_imgcc0,
                     prlp2dsa_output.b, (imgcc0_u32)sizeof(prlp2dsa_output.b),
                     prlp2dsa_temp.b, (imgcc0_u32)sizeof(prlp2dsa_temp.b),
                     prlp2dsa_file.b, (imgcc0_u32)sizeof(prlp2dsa_file.b));
    sa89_imgcc0_make_provider(&prlp2dsa_imgcc0, &ip);
    sa89_set_image_provider(&prlp2dsa_assets, &ip);
    prlp2dsa_ready = 1;
    return 1;
}

void prlp2d_sprite_stack_shutdown(void)
{
    if (!prlp2dsa_ready) return;
    svmb89_uninstall_lazy_bridge(&prlp2dsa_microbridge);
    sa89_reset(&prlp2dsa_assets);
    prlp2dsa_ready = 0;
    prlp2dsa_game_root[0] = '\0';
}

void prlp2d_sprite_stack_tick(unsigned int delta_ms)
{
    sa89_id i;
    if (!prlp2dsa_ready) return;
    for (i = 0U; i < prlp2dsa_assets.player_count; ++i) {
        if (prlp2dsa_assets.players[i].used) sa89_player_step(&prlp2dsa_assets, i, delta_ms);
    }
}

void prlp2d_sprite_stack_render_free(void)
{
    unsigned short i;
    sa89_id p;
    if (!prlp2dsa_ready) return;
    for (i = 0U; i < prlp2dsa_verbs.target_count; ++i) {
        if (!prlp2dsa_verbs.targets[i].used) continue;
        p = prlp2dsa_verbs.targets[i].player_id;
        if (p != SA89_INVALID_ID && p < prlp2dsa_assets.player_count && prlp2dsa_assets.players[p].used) {
            (void)sa89_player_render(&prlp2dsa_assets, p);
        }
    }
}

int prlp2d_sprite_stack_ready(void) { return prlp2dsa_ready; }
int prlp2d_sprite_stack_execute(const char *target, const char *verb, const char *argument)
{
    if (!prlp2dsa_ready) return 0;
    return sv89_execute(&prlp2dsa_verbs, target, verb, argument);
}
int prlp2d_sprite_stack_import_aseprite_memory(const char *asset_name,
                                           const char *sheet_override,
                                           const char *json,
                                           unsigned int json_size)
{
    sa89_id id;
    if (!prlp2dsa_ready) return 0;
    return sv89_aseprite_import_json(&prlp2dsa_assets, asset_name, sheet_override, json, json_size, &id);
}
SpriteAsset89 *prlp2d_sprite_assets(void) { return &prlp2dsa_assets; }
SpriteVerbs89 *prlp2d_sprite_verbs(void) { return &prlp2dsa_verbs; }
AssetRoute89 *prlp2d_asset_routes(void) { return &prlp2dsa_routes; }
SpriteVerbsMicroBridge89 *prlp2d_sprite_microbridge(void) { return &prlp2dsa_microbridge; }
void prlp2d_sprite_stack_set_render_provider(const SA89_RenderProvider *provider)
{
    sa89_set_render_provider(&prlp2dsa_assets, provider);
}


int prlp2d_sprite_stack_resolve_asset(const char *request, sa89_id *out_asset_id)
{
    char logical[AR89_NAME_CAP];
    char gm_logical[AR89_NAME_CAP];
    char path[AR89_PATH_CAP];
    char rooted[AR89_PATH_CAP];
    ar89_u32 gm_frames;
    sa89_id id;
    int have_path;
    int is_gm_strip;
    if (!prlp2dsa_ready || !request || !request[0] || !out_asset_id) return 0;
    if (!ar89_make_renpy_name(AR89_KIND_IMAGE, request, logical, AR89_NAME_CAP)) return 0;
    id = sa89_find_asset(&prlp2dsa_assets, logical);
    if (id != SA89_INVALID_ID) { *out_asset_id = id; return 1; }
    have_path = 0;
    if (prlp2dsa_join(rooted, AR89_PATH_CAP, prlp2dsa_game_root, request) &&
        prlp2dsa_routes.files.exists &&
        prlp2dsa_routes.files.exists(prlp2dsa_routes.files.user, rooted) == AR89_PROVIDER_FOUND) {
        unsigned int i;
        i = 0U;
        while (rooted[i] && i + 1U < AR89_PATH_CAP) { path[i] = rooted[i]; ++i; }
        path[i] = '\0';
        have_path = 1;
        (void)ar89_register_explicit(&prlp2dsa_routes, AR89_KIND_IMAGE, logical, path);
    }
    if (!have_path) have_path = ar89_resolve_request(&prlp2dsa_routes, AR89_KIND_IMAGE, request, path, AR89_PATH_CAP);
    if (!have_path) have_path = ar89_resolve_name(&prlp2dsa_routes, AR89_KIND_IMAGE, logical, path, AR89_PATH_CAP);
    if (!have_path) return 0;
    gm_frames = 0U;
    is_gm_strip = ar89_parse_gamemaker_strip_name(path, gm_logical, AR89_NAME_CAP, &gm_frames);
    if (is_gm_strip) {
        id = sa89_find_asset(&prlp2dsa_assets, gm_logical);
        if (id == SA89_INVALID_ID) {
            if (gm_frames > 65535U) return 0;
            if (!gmss89_define_strip((GMSpritestrip89 *)&prlp2dsa_assets,
                                      gm_logical, "default", path,
                                      (gmss89_id)gm_frames, 80U,
                                      GMSS89_LOOP_FORWARD)) return 0;
            id = sa89_find_asset(&prlp2dsa_assets, gm_logical);
        }
    } else {
        if (!sa89_define_static(&prlp2dsa_assets, logical, path, 1000U)) return 0;
        id = sa89_find_asset(&prlp2dsa_assets, logical);
    }
    if (id == SA89_INVALID_ID) return 0;
    *out_asset_id = id;
    return 1;
}
