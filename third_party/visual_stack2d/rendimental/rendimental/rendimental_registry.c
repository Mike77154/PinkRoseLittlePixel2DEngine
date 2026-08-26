/* rendimental_registry.c - Registro de backends + allocator + errores
 * C89 compatible.
 */

#include "rendimental_internal.h"

#include <stdlib.h> /* malloc/free */

/* Builtins */

#ifndef RENDIMENTAL_ENABLE_OPENGL
#define RENDIMENTAL_ENABLE_OPENGL 1
#endif
const Ren_WindowVTable *rendimental_dummy_window_vtable(void);
#if RENDIMENTAL_ENABLE_OPENGL
void rendimental_gl_fill_vtable(Ren_GfxVTable *out_vt);
#endif
void rendimental_softfb_fill_vtable(Ren_GfxVTable *out_vt);

const Ren_WindowVTable *rendimental_howlund89_window_vtable(void);

/* ------------------------------------------------------------------------- */
/* Allocator global                                                         */
/* ------------------------------------------------------------------------- */

static void *ren__std_malloc(void *user, size_t size) { (void)user; return malloc(size); }
static void  ren__std_free(void *user, void *ptr) { (void)user; free(ptr); }

static Ren_Allocator g_alloc = { ren__std_malloc, ren__std_free, 0 };

void ren__allocator_set(const Ren_Allocator *a)
{
    if (a && a->malloc_fn && a->free_fn) {
        g_alloc = *a;
    } else {
        g_alloc.malloc_fn = ren__std_malloc;
        g_alloc.free_fn = ren__std_free;
        g_alloc.user = 0;
    }
}

void ren__allocator_get(Ren_Allocator *out_a)
{
    if (!out_a) return;
    *out_a = g_alloc;
}

void *ren__malloc(size_t size)
{
    if (size == 0) size = 1;
    return g_alloc.malloc_fn(g_alloc.user, size);
}

void ren__free(void *ptr)
{
    if (!ptr) return;
    g_alloc.free_fn(g_alloc.user, ptr);
}

/* ------------------------------------------------------------------------- */
/* Error global                                                             */
/* ------------------------------------------------------------------------- */

static Ren_Result g_last_error = REN_OK;

void ren__set_last_error(Ren_Result r) { g_last_error = r; }
Ren_Result ren__get_last_error(void) { return g_last_error; }

Ren_Result ren_get_last_error(void)
{
    return ren__get_last_error();
}

const char *ren_result_to_string(Ren_Result r)
{
    switch (r) {
        case REN_OK: return "REN_OK";
        case REN_ERROR_INVALID_ARGUMENT: return "REN_ERROR_INVALID_ARGUMENT";
        case REN_ERROR_BACKEND_NOT_REGISTERED: return "REN_ERROR_BACKEND_NOT_REGISTERED";
        case REN_ERROR_BACKEND_FAILED: return "REN_ERROR_BACKEND_FAILED";
        case REN_ERROR_OUT_OF_MEMORY: return "REN_ERROR_OUT_OF_MEMORY";
        case REN_ERROR_NOT_SUPPORTED: return "REN_ERROR_NOT_SUPPORTED";
        default: return "REN_ERROR_UNKNOWN";
    }
}

/* ------------------------------------------------------------------------- */
/* Registro                                                                 */
/* ------------------------------------------------------------------------- */

static const Ren_WindowVTable *g_win_backends[REN_WIN_BACKEND__COUNT];
static const Ren_GfxVTable    *g_gfx_backends[REN_GFX_BACKEND__COUNT];
static int g_builtins_inited = 0;

static void ren__init_builtins_once(void)
{
#if RENDIMENTAL_ENABLE_OPENGL
    static Ren_GfxVTable s_gl;
#endif
    static Ren_GfxVTable s_softfb;

    if (g_builtins_inited) return;

    /* limpiar */
    {
        int i;
        for (i = 0; i < REN_WIN_BACKEND__COUNT; ++i) g_win_backends[i] = 0;
        for (i = 0; i < REN_GFX_BACKEND__COUNT; ++i) g_gfx_backends[i] = 0;
    }

    /* Default window: dummy */
    g_win_backends[REN_WIN_BACKEND_DEFAULT] = rendimental_dummy_window_vtable();

    /* Universal native-window facade via Howlund Window Maker 89. */
    g_win_backends[REN_WIN_BACKEND_HOWM89] = rendimental_howlund89_window_vtable();

    /* Default gfx: SOFT_FB */
    rendimental_softfb_fill_vtable(&s_softfb);
    g_gfx_backends[REN_GFX_BACKEND_DEFAULT] = &s_softfb;
    g_gfx_backends[REN_GFX_BACKEND_SOFT_FB] = &s_softfb;

    /* Optional: OpenGL immediate */
#if RENDIMENTAL_ENABLE_OPENGL
    rendimental_gl_fill_vtable(&s_gl);
    g_gfx_backends[REN_GFX_BACKEND_GRAPIX_GL] = &s_gl;
#endif

    g_builtins_inited = 1;
}

Ren_Result ren_register_window_backend(Ren_WindowBackend id,
                                       const Ren_WindowVTable *vt)
{
    if (id < 0 || id >= REN_WIN_BACKEND__COUNT) return REN_ERROR_INVALID_ARGUMENT;
    if (!vt) return REN_ERROR_INVALID_ARGUMENT;
    ren__init_builtins_once();
    g_win_backends[id] = vt;
    return REN_OK;
}

Ren_Result ren_register_gfx_backend(Ren_GfxBackend id,
                                    const Ren_GfxVTable *vt)
{
    if (id < 0 || id >= REN_GFX_BACKEND__COUNT) return REN_ERROR_INVALID_ARGUMENT;
    if (!vt) return REN_ERROR_INVALID_ARGUMENT;
    ren__init_builtins_once();
    g_gfx_backends[id] = vt;
    return REN_OK;
}

const Ren_WindowVTable *ren_get_registered_window_backend(Ren_WindowBackend id)
{
    if (id < 0 || id >= REN_WIN_BACKEND__COUNT) return 0;
    ren__init_builtins_once();
    return g_win_backends[id];
}

const Ren_GfxVTable *ren_get_registered_gfx_backend(Ren_GfxBackend id)
{
    if (id < 0 || id >= REN_GFX_BACKEND__COUNT) return 0;
    ren__init_builtins_once();
    return g_gfx_backends[id];
}
