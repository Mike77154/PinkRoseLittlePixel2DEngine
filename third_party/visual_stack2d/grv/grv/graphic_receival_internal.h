#ifndef GRAPHIC_RECEIVAL_INTERNAL_H
#define GRAPHIC_RECEIVAL_INTERNAL_H

#include "graphic_receival.h"

#ifdef __cplusplus
extern "C" {
#endif

struct GRX_Context {
    int            in_use;
    GRX_Config     cfg;
    GRX_Surface    surface;
    GRX_DeviceCaps caps;

    void          *gr_ctx;
    void          *ren_inst;
    void          *host_handle;
};

#ifdef __cplusplus
}
#endif

#endif
