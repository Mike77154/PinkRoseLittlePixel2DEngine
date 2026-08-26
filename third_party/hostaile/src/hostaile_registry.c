/* hostaile_registry.c - backend registry (platform + gfx) */

#include <string.h>

#include "hostaile/hostaile_backend.h"

/* Simple fixed-size registries */
#define HOSTA_MAX_PLATFORM_BACKENDS 32
#define HOSTA_MAX_GFX_BACKENDS      64

static const Host_PlatformVTable* g_platform_backends[HOSTA_MAX_PLATFORM_BACKENDS];
static int g_platform_count = 0;

static const Host_GfxVTable* g_gfx_backends[HOSTA_MAX_GFX_BACKENDS];
static int g_gfx_count = 0;

Host_Result host_register_platform_backend(const Host_PlatformVTable* vt)
{
    int i;

    if (!vt || !vt->name) return HOSTA_ERROR_ARGUMENT;

    /* replace if same name */
    for (i = 0; i < g_platform_count; ++i) {
        if (g_platform_backends[i] && g_platform_backends[i]->name &&
            strcmp(g_platform_backends[i]->name, vt->name) == 0)
        {
            g_platform_backends[i] = vt;
            return HOSTA_OK;
        }
    }

    if (g_platform_count >= HOSTA_MAX_PLATFORM_BACKENDS)
        return HOSTA_ERROR_OUT_OF_MEM;

    g_platform_backends[g_platform_count++] = vt;
    return HOSTA_OK;
}

Host_Result host_register_gfx_backend(const Host_GfxVTable* vt)
{
    int i;

    if (!vt || !vt->name) return HOSTA_ERROR_ARGUMENT;

    for (i = 0; i < g_gfx_count; ++i) {
        if (g_gfx_backends[i] && g_gfx_backends[i]->name &&
            strcmp(g_gfx_backends[i]->name, vt->name) == 0)
        {
            g_gfx_backends[i] = vt;
            return HOSTA_OK;
        }
    }

    if (g_gfx_count >= HOSTA_MAX_GFX_BACKENDS)
        return HOSTA_ERROR_OUT_OF_MEM;

    g_gfx_backends[g_gfx_count++] = vt;
    return HOSTA_OK;
}

const Host_PlatformVTable* host_find_platform_backend(const char* name)
{
    int i;
    if (!name) return 0;

    for (i = 0; i < g_platform_count; ++i) {
        if (g_platform_backends[i] && g_platform_backends[i]->name &&
            strcmp(g_platform_backends[i]->name, name) == 0)
        {
            return g_platform_backends[i];
        }
    }
    return 0;
}

const Host_GfxVTable* host_find_gfx_backend(const char* name)
{
    int i;
    if (!name) return 0;

    for (i = 0; i < g_gfx_count; ++i) {
        if (g_gfx_backends[i] && g_gfx_backends[i]->name &&
            strcmp(g_gfx_backends[i]->name, name) == 0)
        {
            return g_gfx_backends[i];
        }
    }
    return 0;
}
