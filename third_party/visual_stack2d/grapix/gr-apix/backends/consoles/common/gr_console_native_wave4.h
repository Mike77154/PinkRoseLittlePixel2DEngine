#ifndef GR_CONSOLE_NATIVE_WAVE4_H
#define GR_CONSOLE_NATIVE_WAVE4_H

#include "../../../gr_apix.h"
#include "../../common/gr_hosted_profile_backend.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Fourth bring-up wave for public-native console backends.
 *
 * Define one or more of these macros in the cross-build to enable the native
 * presenter path:
 *   GR_APIX_CONSOLE_USE_LIBGBA
 *   GR_APIX_CONSOLE_USE_LIBNDS
 *   GR_APIX_CONSOLE_USE_GBDK
 */

typedef struct GR_GBATarget {
    GR_HostedProfileTarget staged;
    int native_width;
    int native_height;
    int native_ready;
    void *native_ctx;
    unsigned long present_count;
} GR_GBATarget;

typedef struct GR_NDSTarget {
    GR_HostedProfileTarget staged;
    int native_width;
    int native_height;
    int native_ready;
    void *native_ctx;
    unsigned long present_count;
} GR_NDSTarget;

typedef struct GR_GBTarget {
    GR_HostedProfileTarget staged;
    int native_width;
    int native_height;
    int native_ready;
    void *native_ctx;
    unsigned long present_count;
} GR_GBTarget;

typedef struct GR_NESTarget {
    GR_HostedProfileTarget staged;
    int native_width;
    int native_height;
    int native_ready;
    void *native_ctx;
    unsigned long present_count;
} GR_NESTarget;

GR_APIX_API int gr_gba_target_init(GR_GBATarget *target, gr_num width, gr_num height);
GR_APIX_API void gr_gba_target_shutdown(GR_GBATarget *target);
GR_APIX_API gr_unum *gr_gba_target_pixels(GR_GBATarget *target);
GR_APIX_API const gr_unum *gr_gba_target_pixels_const(const GR_GBATarget *target);
GR_APIX_API int gr_gba_target_present(GR_GBATarget *target);

GR_APIX_API int gr_nds_target_init(GR_NDSTarget *target, gr_num width, gr_num height);
GR_APIX_API void gr_nds_target_shutdown(GR_NDSTarget *target);
GR_APIX_API gr_unum *gr_nds_target_pixels(GR_NDSTarget *target);
GR_APIX_API const gr_unum *gr_nds_target_pixels_const(const GR_NDSTarget *target);
GR_APIX_API int gr_nds_target_present(GR_NDSTarget *target);

GR_APIX_API int gr_gb_target_init(GR_GBTarget *target, gr_num width, gr_num height);
GR_APIX_API void gr_gb_target_shutdown(GR_GBTarget *target);
GR_APIX_API gr_unum *gr_gb_target_pixels(GR_GBTarget *target);
GR_APIX_API const gr_unum *gr_gb_target_pixels_const(const GR_GBTarget *target);
GR_APIX_API int gr_gb_target_present(GR_GBTarget *target);

GR_APIX_API int gr_nes_target_init(GR_NESTarget *target, gr_num width, gr_num height);
GR_APIX_API void gr_nes_target_shutdown(GR_NESTarget *target);
GR_APIX_API gr_unum *gr_nes_target_pixels(GR_NESTarget *target);
GR_APIX_API const gr_unum *gr_nes_target_pixels_const(const GR_NESTarget *target);
GR_APIX_API int gr_nes_target_present(GR_NESTarget *target);

#ifdef __cplusplus
}
#endif

#endif /* GR_CONSOLE_NATIVE_WAVE4_H */
