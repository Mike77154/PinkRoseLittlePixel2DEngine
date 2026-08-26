#include "spriteasset89.h"
#include "spriteasset89_softblit.h"
#include "spriteasset89_imgcc0.h"
#include "spriteverbs89.h"
#include "spriteverbs89_assetroute.h"
#include "assetroute89.h"
#include "assetroute89_posix.h"
#include "imgcc0.h"
#include <stdio.h>

#define TEST_OUT (8U*1024U*1024U)
#define TEST_TMP (4U*1024U*1024U)
#define TEST_FILE (8U*1024U*1024U)
#define TEST_FB (640U*360U*4U)
typedef union A_u { void*p; unsigned int u; unsigned char b[TEST_OUT]; } A;
typedef union B_u { void*p; unsigned int u; unsigned char b[TEST_TMP]; } B;
typedef union C_u { void*p; unsigned int u; unsigned char b[TEST_FILE]; } C;
static A ob; static B tb; static C fb; static unsigned char pixels[TEST_FB];
int main(void)
{
    AssetRoute89 routes; AR89_FileProvider files; SpriteAsset89 assets; SpriteVerbs89 verbs;
    SV89_AssetRouteAdapter ra; SA89_Imgcc0Adapter ia; SA89_ImageProvider ip; SA89_RenderProvider rp;
    SA89_SoftBlitTarget target; sa89_id player; unsigned int i; unsigned int nonzero=0U;
    ar89_init(&routes); ar89_posix_make_provider(&files); ar89_set_file_provider(&routes,&files);
    if(!ar89_add_root(&routes,AR89_KIND_IMAGE,"game/assets/sprites",1)) return 2;
    if(!ar89_scan_roots(&routes)) return 3;
    sa89_init(&assets); sv89_init(&verbs,&assets); ra.routes=&routes;ra.static_duration_ms=1000U;
    sv89_set_lazy_asset_provider(&verbs,sv89_assetroute_lazy,&ra);
    sa89_imgcc0_init(&ia,ob.b,(imgcc0_u32)sizeof(ob.b),tb.b,(imgcc0_u32)sizeof(tb.b),fb.b,(imgcc0_u32)sizeof(fb.b));
    sa89_imgcc0_make_provider(&ia,&ip); sa89_set_image_provider(&assets,&ip);
    for(i=0U;i<TEST_FB;++i)pixels[i]=0U;
    target.pixels=pixels;target.width=640U;target.height=360U;target.stride=640U*4U;
    rp.draw=sa89_softblit_draw;rp.user=&target;sa89_set_render_provider(&assets,&rp);
    if(!sv89_execute(&verbs,"player","sprite_play","x_hero:default")) return 4;
    player=sv89_target_player(&verbs,"player"); if(player==SA89_INVALID_ID) return 5;
    sa89_player_set_position(&assets,player,100,100); if(!sa89_player_render(&assets,player)) return 6;
    for(i=0U;i<TEST_FB;++i) if(pixels[i]!=0U){++nonzero;if(nonzero>32U)break;}
    if(nonzero==0U) return 7;
    printf("Sprite stack end-to-end PASS routes=%u asset=%u nonzero=%u\n",(unsigned)routes.entry_count,(unsigned)assets.players[player].asset_id,nonzero);
    return 0;
}
