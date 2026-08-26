#ifndef GRAPIX_GR_APIX_BACKENDS_PC_LINUX32_GR_STUB_LINUX_32_GL_VULKAN_BACKEND_H
#define GRAPIX_GR_APIX_BACKENDS_PC_LINUX32_GR_STUB_LINUX_32_GL_VULKAN_BACKEND_H

#include "../../../gr_apix.h"
#include "../portable/gr_backend_portable.h"

#ifdef __cplusplus
extern "C" {
#endif

static GR_BackendSubmit gr_backend_linux32_vulkan(void)
{
    return gr_backend_sw();
}

static int gr_backend_linux32_vulkan_get_caps(void *user_data, GR_Caps *out_caps)
{
    return gr_sw_backend_get_caps(user_data, out_caps);
}

#ifdef __cplusplus
}
#endif

#endif /* GRAPIX_GR_APIX_BACKENDS_PC_LINUX32_GR_STUB_LINUX_32_GL_VULKAN_BACKEND_H */