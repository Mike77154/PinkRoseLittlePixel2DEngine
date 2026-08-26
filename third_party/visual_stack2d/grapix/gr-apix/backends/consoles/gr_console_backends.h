#ifndef GR_CONSOLE_BACKENDS_H
#define GR_CONSOLE_BACKENDS_H

#include "../../gr_apix.h"
#include "../common/gr_hosted_profile_backend.h"

#ifdef __cplusplus
extern "C" {
#endif

GR_APIX_API GR_BackendSubmit gr_backend_nes(void);
GR_APIX_API int gr_backend_nes_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_gb(void);
GR_APIX_API int gr_backend_gb_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_snes(void);
GR_APIX_API int gr_backend_snes_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_gba(void);
GR_APIX_API int gr_backend_gba_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_nds(void);
GR_APIX_API int gr_backend_nds_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_megadrive(void);
GR_APIX_API int gr_backend_megadrive_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_psx(void);
GR_APIX_API int gr_backend_psx_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_saturn(void);
GR_APIX_API int gr_backend_saturn_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_dreamcast(void);
GR_APIX_API int gr_backend_dreamcast_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_wii(void);
GR_APIX_API int gr_backend_wii_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_wii_u(void);
GR_APIX_API int gr_backend_wii_u_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_gamecube(void);
GR_APIX_API int gr_backend_gamecube_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_ps2(void);
GR_APIX_API int gr_backend_ps2_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_psp(void);
GR_APIX_API int gr_backend_psp_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_ps3(void);
GR_APIX_API int gr_backend_ps3_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_ps4(void);
GR_APIX_API int gr_backend_ps4_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_ps5(void);
GR_APIX_API int gr_backend_ps5_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_xbox(void);
GR_APIX_API int gr_backend_xbox_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_xbox_360(void);
GR_APIX_API int gr_backend_xbox_360_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_xbox_one(void);
GR_APIX_API int gr_backend_xbox_one_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_xbox_series_s(void);
GR_APIX_API int gr_backend_xbox_series_s_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_n64(void);
GR_APIX_API int gr_backend_n64_get_caps(void *user_data, GR_Caps *out_caps);

GR_APIX_API GR_BackendSubmit gr_backend_xbox360(void);
GR_APIX_API int gr_backend_xbox360_get_caps(void *user_data, GR_Caps *out_caps);


#include "common/gr_console_native_wave1.h"
#include "common/gr_console_native_wave2.h"
#include "common/gr_console_native_wave3.h"
#include "common/gr_console_native_wave4.h"

#ifdef __cplusplus
}
#endif

#endif /* GR_CONSOLE_BACKENDS_H */