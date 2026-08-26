#include <stdio.h>
#include <string.h>
#include "prlp2d_audio_stack89.h"
#include "prlp2d_text_stack89.h"
#include "droverb89.h"

static unsigned long pixels;
static int fill_cb(void *u,int x,int y,int w,int h,unsigned long c){(void)u;(void)x;(void)y;(void)c;if(w>0&&h>0)pixels+=(unsigned long)w*(unsigned long)h;return PRLP2DT89_PROVIDER_HANDLED;}
static int alpha_cb(void *u,const unsigned char*m,int mw,int mh,int ms,int x,int y,unsigned long c){(void)u;(void)m;(void)ms;(void)x;(void)y;(void)c;if(mw>0&&mh>0)pixels+=(unsigned long)mw*(unsigned long)mh;return PRLP2DT89_PROVIDER_HANDLED;}
int main(void){
    const char *acfg="[Audio]\nEnabled=1\nBackend=null\nSampleRate=48000\nChannels=2\nFramesPerBuffer=512\nBufferCount=4\n[Text]\nEnabled=1\nPixelSize=8\nFallback5x7=1\n";
    PRLP2DTextOutputProvider89 out;
    PRLP2DAudioStats89 ast;
    PRLP2DTextStats89 tst;
    DroVerb89 dro;
    const char *sa[2];
    unsigned int i;
    if(!prlp2d_audio89_init("game",(AssetRoute89*)0,acfg)) return 10;
    if(!prlp2d_audio89_play("audio/ui_beep.wav","ui",0)) return 11;
    for(i=0U;i<12U;++i)prlp2d_audio89_service(512U);
    prlp2d_audio89_get_stats(&ast);
    if(ast.play_success<1UL) return 12;
    if(!prlp2d_text89_init("game",acfg)) return 20;
    memset(&out,0,sizeof(out));out.fill_rect=fill_cb;out.blit_alpha=alpha_cb;prlp2d_text89_set_output_provider(&out);
    if(!prlp2d_text89_draw("HELLO",0,0,8,0xFFFFFFFFUL)) return 21;
    dro89_init(&dro);if(!prlp2d_text89_register_droverb(&dro,100))return 22;
    sa[0]="text:test";sa[1]="AUDIO_TEXT";if(!dro89_execute(&dro,"show",2,sa))return 23;
    prlp2d_text89_render_displayables();prlp2d_text89_get_stats(&tst);
    if(tst.show_calls<1UL||tst.draw_calls<2UL||pixels==0UL)return 24;
    printf("V644 AUDIO+TEXT PASS plays=%lu services=%lu text_draws=%lu shows=%lu pixels=%lu\n",ast.play_success,ast.services,tst.draw_calls,tst.show_calls,pixels);
    prlp2d_text89_shutdown();prlp2d_audio89_shutdown();return 0;
}
