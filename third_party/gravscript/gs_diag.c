#include <string.h>
#include "gs_diag.h"

void gs_diag_clear(GsDiag *diag)
{
    if (!diag)
        return;

    diag->line = 0;
    diag->col = 0;
    diag->code = 0;
    diag->msg[0] = '\0';
}

void gs_diag_set(GsDiag *diag, gs_u16 line, gs_u16 col, gs_u16 code, const char *msg)
{
    if (!diag)
        return;

    diag->line = line;
    diag->col = col;
    diag->code = code;

    if (msg)
    {
        strncpy(diag->msg, msg, sizeof(diag->msg) - 1u);
        diag->msg[sizeof(diag->msg) - 1u] = '\0';
    }
    else
    {
        diag->msg[0] = '\0';
    }
}
