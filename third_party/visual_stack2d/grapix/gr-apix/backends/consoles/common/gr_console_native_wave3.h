#ifndef GR_CONSOLE_NATIVE_WAVE3_H
#define GR_CONSOLE_NATIVE_WAVE3_H

#include "../../../gr_apix.h"
#include "../../common/gr_hosted_profile_backend.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Third bring-up wave for public-native console backends.
 *
 * Define one or more of these macros in the cross-build to enable the native
 * presenter path:
 *   GR_APIX_CONSOLE_USE_PVSNESLIB
 *   GR_APIX_CONSOLE_USE_SGDK
 *   GR_APIX_CONSOLE_USE_YAUL
 */

typedef struct GR_SNESTarget {
    GR_HostedProfileTarget staged;
    int native_width;
    int native_height;
    int native_ready;
    void *native_ctx;
    unsigned long present_count;
} GR_SNESTarget;

typedef struct GR_MegaDriveTarget {
    GR_HostedProfileTarget staged;
    int native_width;
    int native_height;
    int native_ready;
    void *native_ctx;
    unsigned long present_count;
} GR_MegaDriveTarget;

typedef struct GR_SaturnTarget {
    GR_HostedProfileTarget staged;
    int native_width;
    int native_height;
    int native_stride_pixels;
    int native_ready;
    void *native_ctx;
    unsigned long present_count;
} GR_SaturnTarget;

GR_APIX_API int gr_snes_target_init(GR_SNESTarget *target, gr_num width, gr_num height);
GR_APIX_API void gr_snes_target_shutdown(GR_SNESTarget *target);
GR_APIX_API gr_unum *gr_snes_target_pixels(GR_SNESTarget *target);
GR_APIX_API const gr_unum *gr_snes_target_pixels_const(const GR_SNESTarget *target);
GR_APIX_API int gr_snes_target_present(GR_SNESTarget *target);

GR_APIX_API int gr_megadrive_target_init(GR_MegaDriveTarget *target, gr_num width, gr_num height);
GR_APIX_API void gr_megadrive_target_shutdown(GR_MegaDriveTarget *target);
GR_APIX_API gr_unum *gr_megadrive_target_pixels(GR_MegaDriveTarget *target);
GR_APIX_API const gr_unum *gr_megadrive_target_pixels_const(const GR_MegaDriveTarget *target);
GR_APIX_API int gr_megadrive_target_present(GR_MegaDriveTarget *target);

GR_APIX_API int gr_saturn_target_init(GR_SaturnTarget *target, gr_num width, gr_num height);
GR_APIX_API void gr_saturn_target_shutdown(GR_SaturnTarget *target);
GR_APIX_API gr_unum *gr_saturn_target_pixels(GR_SaturnTarget *target);
GR_APIX_API const gr_unum *gr_saturn_target_pixels_const(const GR_SaturnTarget *target);
GR_APIX_API int gr_saturn_target_present(GR_SaturnTarget *target);

#ifdef __cplusplus
}
#endif

#endif /* GR_CONSOLE_NATIVE_WAVE3_H */
