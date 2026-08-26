#ifndef GRAPIX_GR_APIX_BACKENDS_PC_MACOS32_GR_ALLMACOS32STUBBACKEND_H
#define GRAPIX_GR_APIX_BACKENDS_PC_MACOS32_GR_ALLMACOS32STUBBACKEND_H

#include "../../../gr_apix.h"
#include "../portable/gr_backend_portable.h"

#ifdef __cplusplus
extern "C" {
#endif

static GR_BackendSubmit gr_backend_macos32(void)
{
    return gr_backend_sw();
}

static int gr_backend_macos32_get_caps(void *user_data, GR_Caps *out_caps)
{
    return gr_sw_backend_get_caps(user_data, out_caps);
}

#ifdef __cplusplus
}
#endif

#endif /* GRAPIX_GR_APIX_BACKENDS_PC_MACOS32_GR_ALLMACOS32STUBBACKEND_H */