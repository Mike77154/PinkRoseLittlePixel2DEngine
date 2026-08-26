/* Canonical console presenter backend source. status: public-native | platform: xbox360 | sdk: LibXenon */
#include "../../../../rendimental_internal.h"
#include "../../../common/rend_profiled_window.h"

static Ren_Window *ren__xbox360_create(const Ren_WindowDesc *desc)
{
    static const Ren_ProfiledWindowConfig cfg = { "Xbox 360", 1280, 720, 0 };
    return ren_profiled_window_create(&cfg, desc);
}

static const Ren_WindowVTable g_xbox360_vt = {
    ren__xbox360_create,
    ren_profiled_window_destroy,
    ren_profiled_window_get_client_size,
    ren_profiled_window_get_native_handle,
    ren_profiled_window_present,
    ren_profiled_window_query_interface
};

const Ren_WindowVTable *rendimental_xbox360_window_vtable(void)
{
    return &g_xbox360_vt;
}

Ren_Result rendimental_register_xbox360_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_xbox360_vt);
}
