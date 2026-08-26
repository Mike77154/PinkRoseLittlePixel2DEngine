/* backend_gfx_gl.h - Backend OpenGL genérico para Rendimental */
/* C89 compatible, no conoce HWND ni gr-apix, solo una interfaz de ventana. */

#ifndef BACKEND_GFX_GL_H
#define BACKEND_GFX_GL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "rendimental_internal.h"

/*
 * Interfaz mínima que el backend GL necesita de la "librería de ventana".
 *
 * - user: puntero opaco para la implementación de ventana.
 * - get_client_size: devuelve el área cliente actual (en píxeles).
 * - make_current: asegura que el contexto OpenGL asociado a la ventana
 *   está "current" en el hilo actual. Devuelve 0 = OK, !=0 = error.
 * - swap_buffers: presenta el backbuffer en pantalla.
 *
 * Todo lo relacionado con HWND/HDC/X11/SDL se implementa EN OTRO MÓDULO
 * que rellena esta interfaz.
 */
typedef struct RenGL_WindowFuncs {
    void *user;

    void (*get_client_size)(void *user, int *out_w, int *out_h);
    int  (*make_current)   (void *user);
    void (*swap_buffers)   (void *user);
} RenGL_WindowFuncs;

/*
 * Debes llamar a esta función ANTES de crear la instancia Rendimental
 * con backend REN_GFX_BACKEND_GRAPIX_GL.
 *
 * Por ejemplo, tu backend de ventana Win32 podrá hacer:
 *
 *   RenGL_WindowFuncs f;
 *   f.user = &mi_estructura_win32;
 *   f.get_client_size = mi_get_size;
 *   f.make_current    = mi_make_current_wgl;
 *   f.swap_buffers    = mi_swap_buffers_wgl;
 *   rendimental_gl_set_window_funcs(&f);
 */
void rendimental_gl_set_window_funcs(const RenGL_WindowFuncs *funcs);

/*
 * Rellena un Ren_GfxVTable con implementación OpenGL usando la interfaz
 * anterior. Esta función está pensada para ser llamada desde
 * ren_select_gfx_backend(...) cuando backend == REN_GFX_BACKEND_GRAPIX_GL.
 */
void rendimental_gl_fill_vtable(Ren_GfxVTable *out_vt);

#ifdef __cplusplus
}
#endif

#endif /* BACKEND_GFX_GL_H */
