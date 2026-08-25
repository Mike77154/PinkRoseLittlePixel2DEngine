#ifndef PRLP2D_DISPLAY_STACK89_H
#define PRLP2D_DISPLAY_STACK89_H

#include "genwinconfigc89.h"
#include "gwinvrbs89.h"
#include "generalvideoconfigc89.h"
#include "genvidverbs89.h"
#include "gameplayscreensizec89.h"
#include "gmplyss89.h"

typedef struct PRLP2DDisplayStack89 {
    gwc89_state window;
    gvc89_state video;
    gpss89_state gameplay;
    int ready;
} PRLP2DDisplayStack89;

void prlp2d_display89_init(PRLP2DDisplayStack89 *d);
void prlp2d_display89_set_window_provider(PRLP2DDisplayStack89 *d, const gwc89_provider *p);
void prlp2d_display89_set_video_provider(PRLP2DDisplayStack89 *d, const gvc89_provider *p);
void prlp2d_display89_set_gameplay_provider(PRLP2DDisplayStack89 *d, const gpss89_provider *p);
int prlp2d_display89_load_general_config(PRLP2DDisplayStack89 *d, const char *text);
int prlp2d_display89_action(PRLP2DDisplayStack89 *d, const char *name, const char **argv, int argc);
int prlp2d_display89_condition(const PRLP2DDisplayStack89 *d, const char *name, int *out_truth);

#endif
