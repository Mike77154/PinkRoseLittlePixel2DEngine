#ifndef GS_DIAG_H
#define GS_DIAG_H

#include "gs_cfg.h"
#include "gs_types.h"

typedef struct GsDiag
{
    gs_u16 line;
    gs_u16 col;
    gs_u16 code;
    char   msg[GS_DIAG_MSG];
} GsDiag;

void gs_diag_clear(GsDiag *diag);
void gs_diag_set(GsDiag *diag, gs_u16 line, gs_u16 col, gs_u16 code, const char *msg);

#endif
