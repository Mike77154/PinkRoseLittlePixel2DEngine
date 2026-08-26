/* graphic_receival_bind.c
 *
 * Capa de integración real de Graphic Receival (GRX) con backends concretos:
 *   - gr-apix (GR_Context + GR_BackendSubmit)
 *   - backends de PC: OpenGL, DirectX9, Vulkan, GDI
 *   - backends de consola: SNES, PSX, Dreamcast
 *
 * Objetivo:
 *   - Mirar GRX_Config (OS, modo PC/Consola, tipo de consola, backend PC).
 *   - Elegir el GR_BackendSubmit apropiado.
 *   - Crear un GR_Context y guardarlo dentro de GRX_Context.
 *
 * NOTA:
 *   - Este archivo NO crea ventanas ni framebuffers. Se apoya en que
 *     GRX_Surface->user ya apunte a lo que cada backend necesita
 *     (HDC, IDirect3DDevice9*, VK_Context*, estructuras de PPU, etc.).
 *   - Está pensado como "replicador de pintura + filtro de backends".
 */

#include "graphic_receival.h"
#include "gr-apix/gr_apix.h"

#ifdef _WIN32
/* Para tipos HDC y IDirect3DDevice9, usados por GDI/D3D9 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>
#endif

/* --------------------------------------------------------------------------
 *  Forward declarations de backends gr-apix
 * -------------------------------------------------------------------------- */

/* PC */
GR_BackendSubmit gr_backend_opengl(void);
GR_BackendSubmit gr_backend_vulkan(void);

#ifdef _WIN32
GR_BackendSubmit gr_backend_gdi(void);
void             gr_backend_gdi_set_dc(HDC dc);

GR_BackendSubmit gr_backend_directx(void);
void             gr_backend_dx_set_device(IDirect3DDevice9 *dev);
#endif

/* Consolas */
GR_BackendSubmit gr_backend_snes(void);
GR_BackendSubmit gr_backend_psx(void);
GR_BackendSubmit gr_backend_dreamcast(void);

/* --------------------------------------------------------------------------
 *  API pública de este archivo
 * -------------------------------------------------------------------------- */

GRX_Result grx_bind_backends_auto(GRX_Context *ctx);
void       grx_unbind_backends(GRX_Context *ctx);

/* --------------------------------------------------------------------------
 *  Implementación
 * -------------------------------------------------------------------------- */

GRX_Result grx_bind_backends_auto(GRX_Context *ctx)
{
    GRX_Config cfg;
    const GRX_Surface *surface;
    GR_Context *gctx;
    int w;
    int h;

    if (!ctx) {
        return GRX_ERR_INVALID_ARG;
    }

    if (grx_get_config(ctx, &cfg) != GRX_OK) {
        return GRX_ERR_INVALID_ARG;
    }

    surface = grx_get_surface(ctx);
    if (!surface) {
        return GRX_ERR_NOT_INITIALIZED;
    }

    w = cfg.logical_width;
    h = cfg.logical_height;

    if (w <= 0) w = 320;
    if (h <= 0) h = 240;

    gctx = 0;

    /* ------------------------------------------------------------------
     * Modo PC: elegir backend en función de pc_gfx
     * ------------------------------------------------------------------ */
    if (cfg.render_mode == GRX_RENDER_MODE_PC) {

        switch (cfg.pc_gfx)
        {
        case GRX_PC_GFX_OPENGL:
            /* Backend OpenGL clásico: usa contexto actual.
             * Aquí asumimos que el contexto GL ya está asociado al surface
             * (por ejemplo vía GRX_SurfaceVTable.make_current). */
            gctx = gr_create_context((gr_num)w, (gr_num)h,
                                     gr_backend_opengl(),
                                     (void*)0);
            break;

#ifdef _WIN32
        case GRX_PC_GFX_DIRECTX9:
            /* Para D3D9 necesitamos que surface->user sea un IDirect3DDevice9*.
             * Este archivo sólo enruta el puntero. La creación del device
             * la hace el host (ej. hostaile_win32_dx). */
            if (surface->user) {
                gr_backend_dx_set_device((IDirect3DDevice9*)surface->user);
                gctx = gr_create_context((gr_num)w, (gr_num)h,
                                         gr_backend_directx(),
                                         (void*)0);
            }
            break;

        case GRX_PC_GFX_GDI:
            /* Para GDI esperamos que surface->user sea un HDC válido. */
            if (surface->user) {
                gr_backend_gdi_set_dc((HDC)surface->user);
                gctx = gr_create_context((gr_num)w, (gr_num)h,
                                         gr_backend_gdi(),
                                         (void*)0);
            }
            break;
#endif /* _WIN32 */

        case GRX_PC_GFX_VULKAN:
            /* Para Vulkan usamos user_data como puntero a VK_Context (u otro).
             * Ese contexto debe haber sido creado por el host. */
            gctx = gr_create_context((gr_num)w, (gr_num)h,
                                     gr_backend_vulkan(),
                                     surface->user);
            break;

        case GRX_PC_GFX_DIRECTX11:
        case GRX_PC_GFX_NONE:
        default:
            /* No hay backend gr-apix asociado todavía. */
            return GRX_ERR_UNSUPPORTED;
        }
    }
    /* ------------------------------------------------------------------
     * Modo Consola: usar backends específicos SNES/PSX/Dreamcast
     * ------------------------------------------------------------------ */
    else {

        switch (cfg.console_type)
        {
        case GRX_CONSOLE_SNES:
            /* Backend SNES: típicamente ignora user, pero lo dejamos pasar
             * por si el usuario quiere usarlo como puntero a contexto PPU. */
            gctx = gr_create_context((gr_num)w, (gr_num)h,
                                     gr_backend_snes(),
                                     surface->user);
            break;

        case GRX_CONSOLE_PSX:
            gctx = gr_create_context((gr_num)w, (gr_num)h,
                                     gr_backend_psx(),
                                     surface->user);
            break;

        case GRX_CONSOLE_DREAMCAST:
            gctx = gr_create_context((gr_num)w, (gr_num)h,
                                     gr_backend_dreamcast(),
                                     surface->user);
            break;

        case GRX_CONSOLE_NES:
        case GRX_CONSOLE_N64:
        case GRX_CONSOLE_GAMECUBE:
        case GRX_CONSOLE_WII:
        case GRX_CONSOLE_XBOX:
        case GRX_CONSOLE_XBOX360:
        case GRX_CONSOLE_GENERIC_TILE:
        case GRX_CONSOLE_GENERIC_FRAMEBUFFER:
        case GRX_CONSOLE_NONE:
        default:
            /* Todavía no hay backend concreto implementado para estos. */
            return GRX_ERR_UNSUPPORTED;
        }
    }

    if (!gctx) {
        /* No se pudo crear contexto gráfico; asumimos fallo de backend. */
        return GRX_ERR_BACKEND_FAILURE;
    }

    return grx_set_internal_gr_context(ctx, (void*)gctx);
}

/* Libera el GR_Context asociado, si lo hay.
 * NO destruye el GRX_Context en sí (eso sigue siendo tarea de grx_destroy). */
void grx_unbind_backends(GRX_Context *ctx)
{
    GR_Context *gctx;

    if (!ctx) {
        return;
    }

    gctx = (GR_Context*)grx_get_internal_gr_context(ctx);
    if (gctx) {
        gr_destroy_context(gctx);
        (void)grx_set_internal_gr_context(ctx, (void*)0);
    }

    /* En el futuro, aquí también se podrían liberar:
     *  - ren_inst (rendimental)
     *  - host_handle (hostaile)
     * si este archivo se encarga de crearlos. */
}

/* Fin de graphic_receival_bind.c */
