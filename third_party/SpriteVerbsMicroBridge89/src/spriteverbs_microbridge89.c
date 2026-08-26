#include "spriteverbs_microbridge89.h"
#include <string.h>

static void svmb89_zero(void *p, unsigned int n)
{
    unsigned char *b;
    unsigned int i;
    b = (unsigned char *)p;
    for (i = 0U; i < n; ++i) b[i] = 0U;
}

static void svmb89_copy(char *dst, unsigned int cap, const char *src)
{
    unsigned int i;
    if (!dst || cap == 0U) return;
    i = 0U;
    if (src) {
        while (src[i] && i + 1U < cap) {
            dst[i] = src[i];
            ++i;
        }
    }
    dst[i] = '\0';
}

static int svmb89_eq(const char *a, const char *b)
{
    return a && b && strcmp(a, b) == 0;
}

static int svmb89_resolve(SpriteVerbsMicroBridge89 *bridge,
                          const char *request,
                          char *out_path,
                          unsigned int out_cap)
{
    if (!bridge || !request || !request[0] || !out_path || out_cap == 0U) return 0;
    if (bridge->requests.resolve) {
        if (bridge->requests.resolve(bridge->requests.user, request, out_path, out_cap)) return 1;
    }
    svmb89_copy(out_path, out_cap, request);
    return out_path[0] != '\0';
}

static int svmb89_map_loop(int loop_mode)
{
    if (loop_mode == IS89_LOOP_FORWARD || loop_mode == RL89_LOOP_FORWARD) return SA89_LOOP_FORWARD;
    if (loop_mode == IS89_LOOP_REVERSE || loop_mode == RL89_LOOP_REVERSE) return SA89_LOOP_REVERSE;
    if (loop_mode == IS89_LOOP_PINGPONG || loop_mode == RL89_LOOP_PINGPONG) return SA89_LOOP_PINGPONG;
    return SA89_LOOP_NONE;
}

static SVMB89_Entry *svmb89_add_entry(SpriteVerbsMicroBridge89 *bridge,
                                      const char *asset_name,
                                      const char *clip_name,
                                      int kind)
{
    SVMB89_Entry *e;
    unsigned short i;
    if (!bridge || !asset_name || !asset_name[0] || !clip_name || !clip_name[0]) return 0;
    for (i = 0U; i < bridge->entry_count; ++i) {
        e = &bridge->entries[i];
        if (e->used && e->kind == (unsigned char)kind &&
            svmb89_eq(e->asset_name, asset_name) && svmb89_eq(e->clip_name, clip_name)) {
            return e;
        }
    }
    if (bridge->entry_count >= SVMB89_MAX_ENTRIES) {
        bridge->last_error = SVMB89_ERR_CAPACITY;
        return 0;
    }
    e = &bridge->entries[bridge->entry_count++];
    svmb89_zero(e, (unsigned int)sizeof(*e));
    svmb89_copy(e->asset_name, SVMB89_NAME_CAP, asset_name);
    svmb89_copy(e->clip_name, SVMB89_NAME_CAP, clip_name);
    e->kind = (unsigned char)kind;
    e->used = 1U;
    return e;
}

static sa89_id svmb89_ensure_asset(SpriteVerbsMicroBridge89 *bridge,
                                   const char *asset_name,
                                   int origin_x,
                                   int origin_y)
{
    sa89_id a;
    a = sa89_find_asset(bridge->assets, asset_name);
    if (a != SA89_INVALID_ID) return a;
    return sa89_add_asset(bridge->assets, asset_name, origin_x, origin_y);
}

static int svmb89_add_clip_if_missing(SpriteVerbsMicroBridge89 *bridge,
                                      sa89_id asset,
                                      const char *clip_name,
                                      sa89_id first,
                                      sa89_id count,
                                      int loop_mode)
{
    if (sa89_find_clip(bridge->assets, asset, clip_name) != SA89_INVALID_ID) return 1;
    return sa89_add_clip(bridge->assets, asset, clip_name, first, count, loop_mode) != SA89_INVALID_ID;
}

static int svmb89_import_static(SpriteVerbsMicroBridge89 *bridge, const SVMB89_Entry *e)
{
    const SS89_StaticSprite *s;
    char path[SVMB89_PATH_CAP];
    sa89_id source;
    sa89_id asset;
    sa89_id first;
    int ox;
    int oy;
    int x;
    int y;
    int w;
    int h;
    s = (const SS89_StaticSprite *)e->source;
    if (!s || !s->image_request[0]) return 0;
    asset = sa89_find_asset(bridge->assets, e->asset_name);
    if (asset != SA89_INVALID_ID && sa89_find_clip(bridge->assets, asset, e->clip_name) != SA89_INVALID_ID) return 1;
    if (!svmb89_resolve(bridge, s->image_request, path, SVMB89_PATH_CAP)) return 0;
    ox = s->pivot_q16[0] / SS89_Q16_ONE;
    oy = s->pivot_q16[1] / SS89_Q16_ONE;
    asset = svmb89_ensure_asset(bridge, e->asset_name, ox, oy);
    if (asset == SA89_INVALID_ID) return 0;
    source = sa89_add_source(bridge->assets, path);
    if (source == SA89_INVALID_ID) return 0;
    x = 0; y = 0; w = 0; h = 0;
    if (s->source_enabled) {
        x = s->source.x; y = s->source.y; w = s->source.w; h = s->source.h;
    }
    first = sa89_add_frame(bridge->assets, source, 0U, x, y, w, h,
                           0, 0, e->duration_ms ? e->duration_ms : 1000U);
    if (first == SA89_INVALID_ID) return 0;
    return svmb89_add_clip_if_missing(bridge, asset, e->clip_name, first, 1U, SA89_LOOP_NONE);
}

static int svmb89_import_imageseq(SpriteVerbsMicroBridge89 *bridge, const SVMB89_Entry *e)
{
    const ImageSequencer89 *seqs;
    const IS89_Sequence *seq;
    sa89_id asset;
    sa89_id first;
    is89_id i;
    seqs = (const ImageSequencer89 *)e->source;
    if (!seqs || e->a >= seqs->sequence_count) return 0;
    seq = &seqs->sequences[e->a];
    if (!seq->used || seq->frame_count == 0U) return 0;
    asset = svmb89_ensure_asset(bridge, e->asset_name, 0, 0);
    if (asset == SA89_INVALID_ID) return 0;
    if (sa89_find_clip(bridge->assets, asset, e->clip_name) != SA89_INVALID_ID) return 1;
    if ((unsigned int)bridge->assets->frame_count + (unsigned int)seq->frame_count > (unsigned int)SA89_MAX_FRAMES) return 0;
    first = bridge->assets->frame_count;
    for (i = 0U; i < seq->frame_count; ++i) {
        const IS89_Frame *f;
        char path[SVMB89_PATH_CAP];
        sa89_id source;
        int x;
        int y;
        int w;
        int h;
        f = &seqs->frames[seq->first_frame + i];
        if (!svmb89_resolve(bridge, f->image_request, path, SVMB89_PATH_CAP)) return 0;
        source = sa89_add_source(bridge->assets, path);
        if (source == SA89_INVALID_ID) return 0;
        x = 0; y = 0; w = 0; h = 0;
        if (f->flags & IS89_FRAME_SOURCE_RECT) {
            x = f->source_x; y = f->source_y; w = f->source_w; h = f->source_h;
        }
        if (sa89_add_frame(bridge->assets, source, 0U, x, y, w, h,
                           f->offset_x_q16 / IS89_Q16_ONE,
                           f->offset_y_q16 / IS89_Q16_ONE,
                           f->duration_ms ? f->duration_ms : 1U) == SA89_INVALID_ID) return 0;
    }
    return svmb89_add_clip_if_missing(bridge, asset, e->clip_name, first,
                                      (sa89_id)seq->frame_count,
                                      svmb89_map_loop(seq->loop_mode));
}

static int svmb89_import_renlist(SpriteVerbsMicroBridge89 *bridge, const SVMB89_Entry *e)
{
    const RenList89 *doc;
    const RL89_Animation *a;
    sa89_id asset;
    sa89_id first;
    rl89_id i;
    doc = (const RenList89 *)e->source;
    if (!doc || e->a >= doc->animation_count) return 0;
    a = rl89_animation(doc, (rl89_id)e->a);
    if (!a || a->frame_count == 0U) return 0;
    asset = svmb89_ensure_asset(bridge, e->asset_name, 0, 0);
    if (asset == SA89_INVALID_ID) return 0;
    if (sa89_find_clip(bridge->assets, asset, e->clip_name) != SA89_INVALID_ID) return 1;
    if ((unsigned int)bridge->assets->frame_count + (unsigned int)a->frame_count > (unsigned int)SA89_MAX_FRAMES) return 0;
    first = bridge->assets->frame_count;
    for (i = 0U; i < a->frame_count; ++i) {
        const RL89_Frame *f;
        char path[SVMB89_PATH_CAP];
        sa89_id source;
        f = rl89_frame(doc, (rl89_id)e->a, i);
        if (!f || !svmb89_resolve(bridge, f->request, path, SVMB89_PATH_CAP)) return 0;
        source = sa89_add_source(bridge->assets, path);
        if (source == SA89_INVALID_ID) return 0;
        if (sa89_add_frame(bridge->assets, source, 0U, 0, 0, 0, 0,
                           f->offset_x_q16 / RL89_Q16_ONE,
                           f->offset_y_q16 / RL89_Q16_ONE,
                           f->duration_ms ? f->duration_ms : (a->default_frame_ms ? a->default_frame_ms : 1U)) == SA89_INVALID_ID) return 0;
    }
    return svmb89_add_clip_if_missing(bridge, asset, e->clip_name, first,
                                      (sa89_id)a->frame_count,
                                      svmb89_map_loop(a->loop_mode));
}

static int svmb89_import_tilestrip(SpriteVerbsMicroBridge89 *bridge, const SVMB89_Entry *e)
{
    const TileCell89 *tc;
    const TC89_Atlas *atlas;
    sa89_id asset;
    sa89_id first;
    tc89_u32 i;
    int cx;
    int cy;
    char path[SVMB89_PATH_CAP];
    tc = (const TileCell89 *)e->source;
    if (!tc || e->a >= tc->atlas_count || e->c == 0U) return 0;
    atlas = &tc->atlases[e->a];
    if (!atlas->used) return 0;
    asset = svmb89_ensure_asset(bridge, e->asset_name, 0, 0);
    if (asset == SA89_INVALID_ID) return 0;
    if (sa89_find_clip(bridge->assets, asset, e->clip_name) != SA89_INVALID_ID) return 1;
    if ((unsigned int)bridge->assets->frame_count + e->c > (unsigned int)SA89_MAX_FRAMES) return 0;
    if (!svmb89_resolve(bridge, atlas->image_request, path, SVMB89_PATH_CAP)) return 0;
    first = bridge->assets->frame_count;
    cx = (int)e->b;
    cy = (int)e->d;
    for (i = 0U; i < e->c; ++i) {
        TC89_Rect rect;
        sa89_id source;
        if (cx < 0 || cy < 0 || !tc89_atlas_rect_xy(tc, (tc89_id)e->a, (tc89_u32)cx, (tc89_u32)cy, &rect)) return 0;
        source = sa89_add_source(bridge->assets, path);
        if (source == SA89_INVALID_ID) return 0;
        if (sa89_add_frame(bridge->assets, source, 0U,
                           rect.x, rect.y, rect.w, rect.h,
                           0, 0, e->duration_ms ? e->duration_ms : 100U) == SA89_INVALID_ID) return 0;
        cx += e->x;
        cy += e->y;
    }
    return svmb89_add_clip_if_missing(bridge, asset, e->clip_name, first,
                                      (sa89_id)e->c, e->loop_mode);
}

static int svmb89_import_gmstrip(SpriteVerbsMicroBridge89 *bridge, const SVMB89_Entry *e)
{
    char path[SVMB89_PATH_CAP];
    if (!svmb89_resolve(bridge, e->path, path, SVMB89_PATH_CAP)) return 0;
    if (sa89_find_asset(bridge->assets, e->asset_name) != SA89_INVALID_ID &&
        sa89_find_clip(bridge->assets, sa89_find_asset(bridge->assets, e->asset_name), e->clip_name) != SA89_INVALID_ID) return 1;
    return gmss89_define_strip((GMSpritestrip89 *)bridge->assets,
                               e->asset_name,
                               e->clip_name,
                               path,
                               (gmss89_id)e->a,
                               e->duration_ms ? e->duration_ms : 80U,
                               e->loop_mode);
}

void svmb89_init(SpriteVerbsMicroBridge89 *bridge,
                 SpriteVerbs89 *verbs,
                 SpriteAsset89 *assets)
{
    if (!bridge) return;
    svmb89_zero(bridge, (unsigned int)sizeof(*bridge));
    bridge->verbs = verbs;
    bridge->assets = assets;
}

void svmb89_set_request_provider(SpriteVerbsMicroBridge89 *bridge,
                                 const SVMB89_RequestProvider *provider)
{
    if (!bridge) return;
    if (provider) bridge->requests = *provider;
    else svmb89_zero(&bridge->requests, (unsigned int)sizeof(bridge->requests));
}

int svmb89_install_lazy_bridge(SpriteVerbsMicroBridge89 *bridge)
{
    if (!bridge || !bridge->verbs || !bridge->assets) return 0;
    if (bridge->installed) return 1;
    bridge->fallback_lazy = bridge->verbs->lazy_asset;
    bridge->fallback_lazy_user = bridge->verbs->lazy_asset_user;
    sv89_set_lazy_asset_provider(bridge->verbs, svmb89_lazy_asset, bridge);
    bridge->installed = 1;
    return 1;
}

void svmb89_uninstall_lazy_bridge(SpriteVerbsMicroBridge89 *bridge)
{
    if (!bridge || !bridge->installed || !bridge->verbs) return;
    sv89_set_lazy_asset_provider(bridge->verbs, bridge->fallback_lazy, bridge->fallback_lazy_user);
    bridge->installed = 0;
}

int svmb89_register_staticsprite(SpriteVerbsMicroBridge89 *bridge,
                                 const char *asset_name,
                                 const char *clip_name,
                                 const SS89_StaticSprite *sprite,
                                 unsigned int duration_ms)
{
    SVMB89_Entry *e = svmb89_add_entry(bridge, asset_name, clip_name ? clip_name : "default", SVMB89_KIND_STATIC);
    if (!e || !sprite) return 0;
    e->source = sprite;
    e->duration_ms = duration_ms;
    return 1;
}

int svmb89_register_imagesequence(SpriteVerbsMicroBridge89 *bridge,
                                  const char *asset_name,
                                  const char *clip_name,
                                  const ImageSequencer89 *seqs,
                                  is89_id sequence_id)
{
    SVMB89_Entry *e = svmb89_add_entry(bridge, asset_name, clip_name ? clip_name : "default", SVMB89_KIND_IMAGESEQ);
    if (!e || !seqs) return 0;
    e->source = seqs;
    e->a = sequence_id;
    return 1;
}

int svmb89_register_renlist_animation(SpriteVerbsMicroBridge89 *bridge,
                                      const RenList89 *doc,
                                      rl89_id animation_id)
{
    const RL89_Animation *a;
    SVMB89_Entry *e;
    if (!bridge || !doc) return 0;
    a = rl89_animation(doc, animation_id);
    if (!a) return 0;
    e = svmb89_add_entry(bridge, a->asset_name, a->clip_name, SVMB89_KIND_RENLIST);
    if (!e) return 0;
    e->source = doc;
    e->a = animation_id;
    return 1;
}

int svmb89_register_renlist_all(SpriteVerbsMicroBridge89 *bridge,
                                const RenList89 *doc)
{
    rl89_id i;
    if (!bridge || !doc) return 0;
    for (i = 0U; i < doc->animation_count; ++i) {
        if (!svmb89_register_renlist_animation(bridge, doc, i)) return 0;
    }
    return 1;
}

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
                               int loop_mode)
{
    SVMB89_Entry *e = svmb89_add_entry(bridge, asset_name, clip_name ? clip_name : "default", SVMB89_KIND_TILESTRIP);
    if (!e || !tiles || count == 0U) return 0;
    e->source = tiles;
    e->a = atlas_id;
    e->b = start_x;
    e->c = count;
    e->d = start_y;
    e->x = step_x;
    e->y = step_y;
    e->duration_ms = duration_ms;
    e->loop_mode = (unsigned char)loop_mode;
    return 1;
}

int svmb89_register_gmstrip(SpriteVerbsMicroBridge89 *bridge,
                            const char *asset_name,
                            const char *clip_name,
                            const char *path,
                            gmss89_id frame_count,
                            gmss89_u32 duration_ms,
                            int loop_mode)
{
    SVMB89_Entry *e = svmb89_add_entry(bridge, asset_name, clip_name ? clip_name : "default", SVMB89_KIND_GMSTRIP);
    if (!e || !path || !path[0] || frame_count == 0U) return 0;
    svmb89_copy(e->path, SVMB89_PATH_CAP, path);
    e->a = frame_count;
    e->duration_ms = duration_ms;
    e->loop_mode = (unsigned char)loop_mode;
    return 1;
}

int svmb89_register_gmstrip_auto(SpriteVerbsMicroBridge89 *bridge,
                                 const char *path,
                                 const char *clip_name,
                                 gmss89_u32 duration_ms,
                                 int loop_mode)
{
    char clean[SVMB89_NAME_CAP];
    gmss89_id count;
    if (!path || !gmss89_make_clean_name(path, clean, SVMB89_NAME_CAP) ||
        !gmss89_parse_strip_count(path, &count)) return 0;
    return svmb89_register_gmstrip(bridge, clean, clip_name ? clip_name : "default",
                                   path, count, duration_ms, loop_mode);
}

int svmb89_materialize_asset(SpriteVerbsMicroBridge89 *bridge,
                             const char *asset_name,
                             sa89_id *out_asset_id)
{
    unsigned short i;
    int matched;
    sa89_id asset;
    if (!bridge || !bridge->assets || !asset_name || !asset_name[0]) return 0;
    matched = 0;
    for (i = 0U; i < bridge->entry_count; ++i) {
        const SVMB89_Entry *e = &bridge->entries[i];
        int ok = 0;
        if (!e->used || !svmb89_eq(e->asset_name, asset_name)) continue;
        matched = 1;
        if (e->kind == SVMB89_KIND_STATIC) ok = svmb89_import_static(bridge, e);
        else if (e->kind == SVMB89_KIND_IMAGESEQ) ok = svmb89_import_imageseq(bridge, e);
        else if (e->kind == SVMB89_KIND_RENLIST) ok = svmb89_import_renlist(bridge, e);
        else if (e->kind == SVMB89_KIND_TILESTRIP) ok = svmb89_import_tilestrip(bridge, e);
        else if (e->kind == SVMB89_KIND_GMSTRIP) ok = svmb89_import_gmstrip(bridge, e);
        if (!ok) {
            bridge->last_error = SVMB89_ERR_MATERIALIZE;
            return 0;
        }
    }
    if (!matched) return 0;
    asset = sa89_find_asset(bridge->assets, asset_name);
    if (asset == SA89_INVALID_ID) return 0;
    if (out_asset_id) *out_asset_id = asset;
    return 1;
}

int svmb89_lazy_asset(void *user,
                      SpriteAsset89 *assets,
                      const char *logical_name,
                      sa89_id *out_asset_id)
{
    SpriteVerbsMicroBridge89 *bridge;
    sa89_id id;
    bridge = (SpriteVerbsMicroBridge89 *)user;
    if (!bridge || assets != bridge->assets || !logical_name || !out_asset_id) return 0;
    id = sa89_find_asset(assets, logical_name);
    if (id != SA89_INVALID_ID) {
        *out_asset_id = id;
        return 1;
    }
    if (svmb89_materialize_asset(bridge, logical_name, &id)) {
        *out_asset_id = id;
        return 1;
    }
    if (bridge->fallback_lazy) {
        return bridge->fallback_lazy(bridge->fallback_lazy_user, assets, logical_name, out_asset_id);
    }
    return 0;
}

const char *svmb89_error_string(int code)
{
    if (code == SVMB89_ERR_NONE) return "ok";
    if (code == SVMB89_ERR_ARGUMENT) return "argument";
    if (code == SVMB89_ERR_CAPACITY) return "capacity";
    if (code == SVMB89_ERR_SOURCE) return "source";
    if (code == SVMB89_ERR_MATERIALIZE) return "materialize";
    return "unknown";
}
