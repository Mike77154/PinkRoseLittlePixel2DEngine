#ifndef GR_CONSOLE_NATIVE_WAVE2_H
#define GR_CONSOLE_NATIVE_WAVE2_H

#include "../../../gr_apix.h"
#include "../../common/gr_hosted_profile_backend.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Second bring-up wave for public-native console backends.
 *
 * Define one or more of these macros in the cross-build to enable the native
 * presenter path:
 *   GR_APIX_CONSOLE_USE_PSN00BSDK
 *   GR_APIX_CONSOLE_USE_PS2SDK
 *   GR_APIX_CONSOLE_USE_LIBOGC
 */

typedef struct GR_PS1Target {
    GR_HostedProfileTarget staged;
    int native_width;
    int native_height;
    int native_ready;
    int front_buffer;
    void *native_ctx;
    unsigned long present_count;
} GR_PS1Target;

typedef struct GR_PS2Target {
    GR_HostedProfileTarget staged;
    int native_width;
    int native_height;
    int native_ready;
    void *native_ctx;
    unsigned long present_count;
} GR_PS2Target;

typedef struct GR_GameCubeTarget {
    GR_HostedProfileTarget staged;
    int native_width;
    int native_height;
    int native_ready;
    void *native_ctx;
    unsigned long present_count;
} GR_GameCubeTarget;

typedef struct GR_WiiTarget {
    GR_HostedProfileTarget staged;
    int native_width;
    int native_height;
    int native_ready;
    void *native_ctx;
    unsigned long present_count;
} GR_WiiTarget;

GR_APIX_API int gr_ps1_target_init(GR_PS1Target *target, gr_num width, gr_num height);
GR_APIX_API void gr_ps1_target_shutdown(GR_PS1Target *target);
GR_APIX_API gr_unum *gr_ps1_target_pixels(GR_PS1Target *target);
GR_APIX_API const gr_unum *gr_ps1_target_pixels_const(const GR_PS1Target *target);
GR_APIX_API int gr_ps1_target_present(GR_PS1Target *target);

GR_APIX_API int gr_ps2_target_init(GR_PS2Target *target, gr_num width, gr_num height);
GR_APIX_API void gr_ps2_target_shutdown(GR_PS2Target *target);
GR_APIX_API gr_unum *gr_ps2_target_pixels(GR_PS2Target *target);
GR_APIX_API const gr_unum *gr_ps2_target_pixels_const(const GR_PS2Target *target);
GR_APIX_API int gr_ps2_target_present(GR_PS2Target *target);

GR_APIX_API int gr_gamecube_target_init(GR_GameCubeTarget *target, gr_num width, gr_num height);
GR_APIX_API void gr_gamecube_target_shutdown(GR_GameCubeTarget *target);
GR_APIX_API gr_unum *gr_gamecube_target_pixels(GR_GameCubeTarget *target);
GR_APIX_API const gr_unum *gr_gamecube_target_pixels_const(const GR_GameCubeTarget *target);
GR_APIX_API int gr_gamecube_target_present(GR_GameCubeTarget *target);

GR_APIX_API int gr_wii_target_init(GR_WiiTarget *target, gr_num width, gr_num height);
GR_APIX_API void gr_wii_target_shutdown(GR_WiiTarget *target);
GR_APIX_API gr_unum *gr_wii_target_pixels(GR_WiiTarget *target);
GR_APIX_API const gr_unum *gr_wii_target_pixels_const(const GR_WiiTarget *target);
GR_APIX_API int gr_wii_target_present(GR_WiiTarget *target);

#ifdef __cplusplus
}
#endif

#endif /* GR_CONSOLE_NATIVE_WAVE2_H */
