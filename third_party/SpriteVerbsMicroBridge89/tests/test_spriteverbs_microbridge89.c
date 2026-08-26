#include <stdio.h>
#include <string.h>
#include "spriteverbs_microbridge89.h"

static int fake_acquire(void *user, const char *path,
                        sa89_u32 *handle, sa89_u32 *w, sa89_u32 *h,
                        sa89_u32 *frames)
{
    (void)user;
    if (!path || !handle || !w || !h || !frames) return SA89_PROVIDER_ERROR;
    *handle = 1U;
    if (strstr(path, "strip4")) { *w = 40U; *h = 10U; }
    else { *w = 16U; *h = 16U; }
    *frames = 1U;
    return SA89_PROVIDER_HANDLED;
}
static int fake_get(void *user, sa89_u32 handle, sa89_u32 frame, SA89_ImageView *view)
{
    static sa89_u8 px[16U * 16U * 4U];
    (void)user; (void)handle; (void)frame;
    if (!view) return SA89_PROVIDER_ERROR;
    view->pixels = px; view->width = 16U; view->height = 16U; view->stride = 64U;
    return SA89_PROVIDER_HANDLED;
}
static void fake_release(void *user, sa89_u32 handle) { (void)user; (void)handle; }
static int fake_resolve(void *user, const char *request, char *out, unsigned int cap)
{
    unsigned int i = 0U;
    (void)user;
    if (!request || !out || cap == 0U) return 0;
    while (request[i] && i + 1U < cap) { out[i] = request[i]; ++i; }
    out[i] = '\0';
    return request[i] == '\0';
}
static int fallback(void *user, SpriteAsset89 *assets, const char *name, sa89_id *out)
{
    (void)user;
    if (strcmp(name, "fallback") != 0) return 0;
    if (!sa89_define_static(assets, "fallback", "fallback.png", 1000U)) return 0;
    *out = sa89_find_asset(assets, "fallback");
    return *out != SA89_INVALID_ID;
}

int main(void)
{
    SpriteAsset89 assets;
    SpriteVerbs89 verbs;
    SpriteVerbsMicroBridge89 bridge;
    SA89_ImageProvider image;
    SVMB89_RequestProvider req;
    SS89_StaticSprite stat;
    ImageSequencer89 seqs;
    is89_id seq;
    RenList89 ren;
    TileCell89 tiles;
    tc89_id atlas;
    const char *ren_text;
    sa89_id a;

    sa89_init(&assets);
    image.acquire = fake_acquire; image.get_frame = fake_get; image.release = fake_release; image.user = 0;
    sa89_set_image_provider(&assets, &image);
    sv89_init(&verbs, &assets);
    sv89_set_lazy_asset_provider(&verbs, fallback, 0);
    svmb89_init(&bridge, &verbs, &assets);
    req.resolve = fake_resolve; req.user = 0;
    svmb89_set_request_provider(&bridge, &req);
    if (!svmb89_install_lazy_bridge(&bridge)) return 1;

    ss89_init(&stat);
    if (!ss89_set_image(&stat, "portrait.png")) return 2;
    ss89_set_source_rect(&stat, 1, 2, 8, 9);
    if (!svmb89_register_staticsprite(&bridge, "portrait", "default", &stat, 500U)) return 3;

    is89_init(&seqs);
    seq = is89_sequence_begin(&seqs, "run");
    if (seq == IS89_INVALID_ID) return 4;
    if (is89_sequence_add_frame(&seqs, seq, "run0.png", 60U) == IS89_INVALID_ID) return 5;
    if (is89_sequence_add_frame(&seqs, seq, "run1.png", 70U) == IS89_INVALID_ID) return 6;
    if (!is89_sequence_set_loop(&seqs, seq, IS89_LOOP_FORWARD)) return 7;
    if (!svmb89_register_imagesequence(&bridge, "hero", "run", &seqs, seq)) return 8;

    rl89_init(&ren);
    ren_text = "image flame burn:\n    frame \\\"fire0.png\\\" for 40\n    frame \\\"fire1.png\\\" for 50\n    repeat\n";
    /* The parser expects ordinary quoted strings; remove backslash helpers in-place by using a second literal. */
    ren_text = "image flame burn:\n    frame \"fire0.png\" for 40\n    frame \"fire1.png\" for 50\n    repeat\n";
    if (!rl89_parse(&ren, ren_text, (rl89_u32)strlen(ren_text))) return 9;
    if (!svmb89_register_renlist_all(&bridge, &ren)) return 10;

    tc89_init(&tiles);
    atlas = tc89_add_atlas(&tiles, "fx", "atlas.png", 64U, 16U, 16U, 16U, 0U, 0U, 0U, 0U);
    if (atlas == TC89_INVALID_ID) return 11;
    if (!svmb89_register_tile_strip(&bridge, "spark", "pulse", &tiles, atlas, 0U, 0U, 1, 0, 4U, 30U, SA89_LOOP_FORWARD)) return 12;

    if (!svmb89_register_gmstrip(&bridge, "walk", "default", "walk_strip4.png", 4U, 80U, SA89_LOOP_FORWARD)) return 13;

    if (!sv89_execute(&verbs, "t0", "sprite_play", "portrait:default")) return 14;
    if (!sv89_execute(&verbs, "t1", "sprite_play", "hero:run")) return 15;
    if (!sv89_execute(&verbs, "t2", "sprite_play", "flame:burn")) return 16;
    if (!sv89_execute(&verbs, "t3", "sprite_play", "spark:pulse")) return 17;
    if (!sv89_execute(&verbs, "t4", "sprite_play", "walk:default")) return 18;
    if (!sv89_execute(&verbs, "t5", "sprite_play", "fallback:default")) return 19;

    a = sa89_find_asset(&assets, "walk");
    if (a == SA89_INVALID_ID) return 20;
    if (sa89_find_clip(&assets, a, "default") == SA89_INVALID_ID) return 21;
    if (assets.clips[sa89_find_clip(&assets, a, "default")].frame_count != 4U) return 22;

    printf("SpriteVerbsMicroBridge89 PASS assets=%u clips=%u frames=%u entries=%u\n",
           (unsigned)assets.asset_count, (unsigned)assets.clip_count,
           (unsigned)assets.frame_count, (unsigned)bridge.entry_count);
    return 0;
}
