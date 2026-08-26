/* rendimental_backend.h - API para implementar backends (ventana / gfx)
 *
 * ✅ Diseñado para "lego": el core no depende de Win32/SDL/X11/etc.
 *    Esos detalles viven en los backends.
 *
 * C89 compatible.
 */

#ifndef RENDIMENTAL_BACKEND_H
#define RENDIMENTAL_BACKEND_H

#ifdef __cplusplus
extern "C" {
#endif

#include "rendimental.h"

/* Forward decls para evitar ciclos */
struct Ren_WindowVTable;
struct Ren_GfxVTable;

/* ------------------------------------------------------------------------- */
/* Estructuras base (prefijo común)                                          */
/* ------------------------------------------------------------------------- */

/*
 * Backends pueden definir structs propios que "empiecen" con esta base:
 *
 *   typedef struct MyWindow {
 *       Ren_Window base;
 *       ...
 *   } MyWindow;
 */
struct Ren_Window {
    const struct Ren_WindowVTable *vt;
    void *impl; /* backend-specific */
};

struct Ren_GfxDevice {
    const struct Ren_GfxVTable *vt;
    void *impl; /* backend-specific */
};

/* ------------------------------------------------------------------------- */
/* VTables                                                                   */
/* ------------------------------------------------------------------------- */

typedef struct Ren_WindowVTable {
    Ren_Window *(*create)(const Ren_WindowDesc *desc);
    void        (*destroy)(Ren_Window *win);

    void        (*get_client_size)(Ren_Window *win, int *w, int *h);
    void       *(*get_native_handle)(Ren_Window *win);

    /* Present opcional (algunos gfx ya hacen present internamente). */
    void        (*present)(Ren_Window *win);

    /* Extensión opcional para puertos/bridges (COM-like). */
    void       *(*query_interface)(Ren_Window *win, const char *iid);
} Ren_WindowVTable;

typedef struct Ren_GfxVTable {
    Ren_GfxDevice *(*create)(Ren_Window *win, const Ren_GfxDesc *desc);
    void           (*destroy)(Ren_GfxDevice *dev);
    void           (*resize) (Ren_GfxDevice *dev, int w, int h);

    void           (*begin_frame)(Ren_GfxDevice *dev);
    void           (*clear)      (Ren_GfxDevice *dev, unsigned long argb);
    void           (*end_frame)  (Ren_GfxDevice *dev);

    void           (*draw_rect)(Ren_GfxDevice *dev,
                                int x, int y, int w, int h,
                                unsigned long argb);

    /* Extensión opcional (por ejemplo para exponer un framebuffer). */
    void          *(*query_interface)(Ren_GfxDevice *dev, const char *iid);
} Ren_GfxVTable;

/* ------------------------------------------------------------------------- */
/* Registro de backends                                                      */
/* ------------------------------------------------------------------------- */

Ren_Result ren_register_window_backend(Ren_WindowBackend id,
                                       const Ren_WindowVTable *vt);

Ren_Result ren_register_gfx_backend   (Ren_GfxBackend id,
                                       const Ren_GfxVTable *vt);

const Ren_WindowVTable *ren_get_registered_window_backend(Ren_WindowBackend id);
const Ren_GfxVTable    *ren_get_registered_gfx_backend   (Ren_GfxBackend id);

/* ------------------------------------------------------------------------- */
/* IIDs (interfaces opcionales)                                              */
/* ------------------------------------------------------------------------- */

typedef struct Ren_SoftFB_Attach {
    void *user;
    void (*attach)(void *user, const Ren_SoftFB_View *view);
} Ren_SoftFB_Attach;

#define REN_IID_GL_WINDOWFUNCS "REN_IID_GL_WINDOWFUNCS_v1"
#define REN_IID_SOFTFB_VIEW    "REN_IID_SOFTFB_VIEW_v1"
#define REN_IID_SOFTFB_ATTACH  "REN_IID_SOFTFB_ATTACH_v1"
#define REN_IID_PROFILE_NAME   "REN_IID_PROFILE_NAME_v1"

#ifdef __cplusplus
}
#endif

#endif /* RENDIMENTAL_BACKEND_H */
