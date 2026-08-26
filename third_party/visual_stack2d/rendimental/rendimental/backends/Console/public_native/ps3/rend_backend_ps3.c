/* Canonical console presenter backend source. status: public-native | platform: ps3 | sdk: PSL1GHT */
#include "../../../../rendimental_internal.h"
#include "../../../common/rend_profiled_window.h"

static Ren_Window *ren__ps3_create(const Ren_WindowDesc *desc)
{
    static const Ren_ProfiledWindowConfig cfg = { "PS3", 1280, 720, 0 };
    return ren_profiled_window_create(&cfg, desc);
}

static const Ren_WindowVTable g_ps3_vt = {
    ren__ps3_create,
    ren_profiled_window_destroy,
    ren_profiled_window_get_client_size,
    ren_profiled_window_get_native_handle,
    ren_profiled_window_present,
    ren_profiled_window_query_interface
};

const Ren_WindowVTable *rendimental_ps3_window_vtable(void)
{
    return &g_ps3_vt;
}

Ren_Result rendimental_register_ps3_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_ps3_vt);
}
