#include "../../../rendimental_internal.h"
#include "../../common/rend_profiled_window.h"

static Ren_Window *ren__macos64_create(const Ren_WindowDesc *desc)
{
    static const Ren_ProfiledWindowConfig cfg = { "MacOS64", 640, 480, 0 };
    return ren_profiled_window_create(&cfg, desc);
}

static const Ren_WindowVTable g_macos64_vt = {
    ren__macos64_create,
    ren_profiled_window_destroy,
    ren_profiled_window_get_client_size,
    ren_profiled_window_get_native_handle,
    ren_profiled_window_present,
    ren_profiled_window_query_interface
};

const Ren_WindowVTable *rendimental_macos64_window_vtable(void)
{
    return &g_macos64_vt;
}

Ren_Result rendimental_register_macos64_window_backend(Ren_WindowBackend id)
{
    return ren_register_window_backend(id, &g_macos64_vt);
}
