#ifndef GR_CONSOLE_NATIVE_WAVE1_H
#define GR_CONSOLE_NATIVE_WAVE1_H

#include "../../../gr_apix.h"
#include "../../common/gr_hosted_profile_backend.h"

#ifdef __cplusplus
extern "C" {
#endif

/* First bring-up wave for public-native console backends.
 *
 * Define one of these macros in the cross-build to enable the native path:
 *   GR_APIX_CONSOLE_USE_LIBDRAGON
 *   GR_APIX_CONSOLE_USE_KOS
 *   GR_APIX_CONSOLE_USE_PSPSDK
 */

typedef struct GR_N64Target {
    GR_HostedProfileTarget staged;
    int native_width;
    int native_height;
    int native_ready;
    unsigned long present_count;
    int present_x;
    int present_y;
    int present_w;
    int present_h;
} GR_N64Target;

typedef struct GR_DreamcastTarget {
    GR_HostedProfileTarget staged;
    int native_width;
    int native_height;
    int native_ready;
    unsigned long present_count;
    int present_x;
    int present_y;
    int present_w;
    int present_h;
} GR_DreamcastTarget;

typedef struct GR_PSPTarget {
    GR_HostedProfileTarget staged;
    int native_width;
    int native_height;
    int native_ready;
    unsigned long present_count;
    int present_x;
    int present_y;
    int present_w;
    int present_h;
    int front_buffer;
    unsigned short *buffers[2];
} GR_PSPTarget;

GR_APIX_API int gr_n64_target_init(GR_N64Target *target, gr_num width, gr_num height);
GR_APIX_API void gr_n64_target_shutdown(GR_N64Target *target);
GR_APIX_API gr_unum *gr_n64_target_pixels(GR_N64Target *target);
GR_APIX_API const gr_unum *gr_n64_target_pixels_const(const GR_N64Target *target);
GR_APIX_API int gr_n64_target_present(GR_N64Target *target);

GR_APIX_API int gr_dreamcast_target_init(GR_DreamcastTarget *target, gr_num width, gr_num height);
GR_APIX_API void gr_dreamcast_target_shutdown(GR_DreamcastTarget *target);
GR_APIX_API gr_unum *gr_dreamcast_target_pixels(GR_DreamcastTarget *target);
GR_APIX_API const gr_unum *gr_dreamcast_target_pixels_const(const GR_DreamcastTarget *target);
GR_APIX_API int gr_dreamcast_target_present(GR_DreamcastTarget *target);

GR_APIX_API int gr_psp_target_init(GR_PSPTarget *target, gr_num width, gr_num height);
GR_APIX_API void gr_psp_target_shutdown(GR_PSPTarget *target);
GR_APIX_API gr_unum *gr_psp_target_pixels(GR_PSPTarget *target);
GR_APIX_API const gr_unum *gr_psp_target_pixels_const(const GR_PSPTarget *target);
GR_APIX_API int gr_psp_target_present(GR_PSPTarget *target);

#ifdef __cplusplus
}
#endif

#endif /* GR_CONSOLE_NATIVE_WAVE1_H */
