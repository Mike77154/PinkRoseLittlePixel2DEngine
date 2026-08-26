/* gfx_null.c - portable no-op gfx backend */

#include <stdlib.h>
#include <string.h>

#include "hostaile/hostaile_backend.h"

typedef struct Null_GfxState {
    int dummy;
} Null_GfxState;

static Host_Result null_create(Host_Window* owner_window, const Host_GfxDesc* desc, void** out_gfx_state)
{
    Null_GfxState* st;
    (void)owner_window;
    (void)desc;

    if (!out_gfx_state) return HOSTA_ERROR_ARGUMENT;

    st = (Null_GfxState*)malloc(sizeof(Null_GfxState));
    if (!st) return HOSTA_ERROR_OUT_OF_MEM;
    memset(st, 0, sizeof(Null_GfxState));

    *out_gfx_state = st;
    return HOSTA_OK;
}

static void null_destroy(void* gfx_state)
{
    if (gfx_state) free(gfx_state);
}

static Host_Result null_resize(void* gfx_state, int w, int h)
{
    (void)gfx_state;
    (void)w;
    (void)h;
    return HOSTA_OK;
}

static Host_Result null_make_current(void* gfx_state)
{
    (void)gfx_state;
    return HOSTA_OK;
}

static Host_Result null_present(void* gfx_state)
{
    (void)gfx_state;
    return HOSTA_OK;
}

static Host_Result null_lock_pixels(void* gfx_state, Host_PixelBuffer* out)
{
    (void)gfx_state;
    (void)out;
    return HOSTA_ERROR_UNSUPPORTED;
}

static void null_unlock_pixels(void* gfx_state)
{
    (void)gfx_state;
}

static Host_Result null_query(void* gfx_state, HostA_U32 iid, Host_NativeHandle* out)
{
    (void)gfx_state;
    (void)iid;
    if (!out) return HOSTA_ERROR_ARGUMENT;
    out->ptr = 0;
    out->uptr = 0;
    return HOSTA_ERROR_UNSUPPORTED;
}

static const Host_GfxVTable g_null_vt = {
    "null",
    null_create,
    null_destroy,
    null_resize,
    null_make_current,
    null_present,
    null_lock_pixels,
    null_unlock_pixels,
    null_query
};

void hostaile_register_gfx_null(void)
{
    host_register_gfx_backend(&g_null_vt);
}
