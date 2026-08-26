#include "gr_hosted_profile_backend.h"

#include <string.h>
#include <stdlib.h>

static void gr__hosted_profile_submit(void *user, const GR_Command *cmd)
{
    GR_BackendSubmit sw_submit;
    GR_HostedProfileTarget *target = (GR_HostedProfileTarget*)user;

    if (!target || !cmd) return;
    sw_submit = gr_backend_sw();
    if (!sw_submit) return;
    sw_submit((void*)&target->sw, cmd);
}

int gr_hosted_profile_target_init(GR_HostedProfileTarget *target,
                                  gr_num width,
                                  gr_num height,
                                  gr_unum *pixels,
                                  int stride_pixels,
                                  const char *profile_name)
{
    size_t total;

    if (!target || width <= 0 || height <= 0) return 0;

    memset(target, 0, sizeof(*target));
    target->width = (int)width;
    target->height = (int)height;
    target->stride_pixels = (stride_pixels > 0) ? stride_pixels : (int)width;
    target->profile_name = profile_name ? profile_name : "hosted";

    if (!pixels) {
        total = (size_t)target->stride_pixels * (size_t)target->height;
        target->owned_pixels = (gr_unum*)calloc(total, sizeof(gr_unum));
        if (!target->owned_pixels) return 0;
        pixels = target->owned_pixels;
        target->owns_pixels = 1;
    }

    gr_sw_backend_init(&target->sw, width, height, pixels, target->stride_pixels);
    target->frame_counter = 0ul;
    return 1;
}

void gr_hosted_profile_target_shutdown(GR_HostedProfileTarget *target)
{
    if (!target) return;
    gr_sw_backend_shutdown(&target->sw);
    if (target->owned_pixels) free(target->owned_pixels);
    memset(target, 0, sizeof(*target));
}

int gr_hosted_profile_target_set_target(GR_HostedProfileTarget *target,
                                        gr_num width,
                                        gr_num height,
                                        gr_unum *pixels,
                                        int stride_pixels)
{
    if (!target || !pixels || width <= 0 || height <= 0) return 0;
    if (target->owned_pixels) {
        free(target->owned_pixels);
        target->owned_pixels = 0;
        target->owns_pixels = 0;
    }
    target->width = (int)width;
    target->height = (int)height;
    target->stride_pixels = (stride_pixels > 0) ? stride_pixels : (int)width;
    gr_sw_backend_set_target(&target->sw, pixels, target->stride_pixels);
    target->sw.width = width;
    target->sw.height = height;
    return 1;
}

gr_unum *gr_hosted_profile_target_pixels(GR_HostedProfileTarget *target)
{
    if (!target) return 0;
    return target->sw.pixels;
}

const gr_unum *gr_hosted_profile_target_pixels_const(const GR_HostedProfileTarget *target)
{
    if (!target) return 0;
    return target->sw.pixels;
}

int gr_hosted_profile_target_present(GR_HostedProfileTarget *target)
{
    if (!target) return 0;
    target->frame_counter++;
    return 1;
}

GR_BackendSubmit gr_hosted_profile_backend_submit(void)
{
    return gr__hosted_profile_submit;
}
