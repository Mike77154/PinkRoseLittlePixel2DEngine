#ifndef PRLP2D_HOWLUND_WINDOW89_H
#define PRLP2D_HOWLUND_WINDOW89_H

#include "genwinconfigc89.h"
#include "howm89.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PRLP2DHowlundWindow89 {
    HOWM89_Window *window;
    int fullscreen;
    int created;
} PRLP2DHowlundWindow89;

void prlp2d_howlund89_init(PRLP2DHowlundWindow89 *state);
void prlp2d_howlund89_make_provider(PRLP2DHowlundWindow89 *state, gwc89_provider *out_provider);
void *prlp2d_howlund89_native_handle(PRLP2DHowlundWindow89 *state);
HOWM89_Window *prlp2d_howlund89_window(PRLP2DHowlundWindow89 *state);

#ifdef __cplusplus
}
#endif

#endif
