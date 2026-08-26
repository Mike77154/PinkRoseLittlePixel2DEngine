#ifndef GR_HOSTED_PROFILE_BACKEND_H
#define GR_HOSTED_PROFILE_BACKEND_H

#include "../../gr_apix.h"
#include "../PC/portable/gr_backend_portable.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct GR_HostedProfileTarget {
    GR_SWBackend sw;
    gr_unum *owned_pixels;
    int owns_pixels;
    int width;
    int height;
    int stride_pixels;
    const char *profile_name;
    unsigned long frame_counter;
} GR_HostedProfileTarget;

GR_APIX_API int gr_hosted_profile_target_init(GR_HostedProfileTarget *target,
                                              gr_num width,
                                              gr_num height,
                                              gr_unum *pixels,
                                              int stride_pixels,
                                              const char *profile_name);
GR_APIX_API void gr_hosted_profile_target_shutdown(GR_HostedProfileTarget *target);
GR_APIX_API int gr_hosted_profile_target_set_target(GR_HostedProfileTarget *target,
                                                    gr_num width,
                                                    gr_num height,
                                                    gr_unum *pixels,
                                                    int stride_pixels);
GR_APIX_API gr_unum *gr_hosted_profile_target_pixels(GR_HostedProfileTarget *target);
GR_APIX_API const gr_unum *gr_hosted_profile_target_pixels_const(const GR_HostedProfileTarget *target);
GR_APIX_API int gr_hosted_profile_target_present(GR_HostedProfileTarget *target);
GR_APIX_API GR_BackendSubmit gr_hosted_profile_backend_submit(void);

#ifdef __cplusplus
}
#endif

#endif /* GR_HOSTED_PROFILE_BACKEND_H */
