#include "gr_apix.h"
#include "../portable/gr_backend_portable.h"

GR_BackendSubmit gr_backend_vulkan(void)
{
    return gr_backend_sw();
}

int gr_backend_vulkan_get_caps(void *user_data, GR_Caps *out_caps)
{
    return gr_sw_backend_get_caps(user_data, out_caps);
}
