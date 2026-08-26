/* rendimental.h - Núcleo agnóstico de ventana + gfx para PinkRose/Rendimental
 *
 * 🧩 "Lego-ready": el core es agnóstico; backends se registran por vtable.
 * C89 compatible.
 */

#ifndef RENDIMENTAL_H
#define RENDIMENTAL_H

#ifdef __cplusplus
extern "C" {
#endif

/* Versionado */
#define RENDIMENTAL_VERSION_MAJOR 0
#define RENDIMENTAL_VERSION_MINOR 2
#define RENDIMENTAL_VERSION_PATCH 0

/* Tipos opacos para usuarios normales */
typedef struct Ren_Instance   Ren_Instance;
typedef struct Ren_Window     Ren_Window;
typedef struct Ren_GfxDevice  Ren_GfxDevice;

/* Resultados / errores */
typedef enum Ren_Result {
    REN_OK = 0,
    REN_ERROR_INVALID_ARGUMENT = -1,
    REN_ERROR_BACKEND_NOT_REGISTERED = -2,
    REN_ERROR_BACKEND_FAILED = -3,
    REN_ERROR_OUT_OF_MEMORY = -4,
    REN_ERROR_NOT_SUPPORTED = -5
} Ren_Result;

/* Enumeraciones lógicas de backend.
 * La implementación real decide cómo mapearlas.
 */
typedef enum Ren_WindowBackend {
    REN_WIN_BACKEND_DEFAULT = 0,
    REN_WIN_BACKEND_HOWM89,
    REN_WIN_BACKEND_SDL2,
    REN_WIN_BACKEND_X11,
    REN_WIN_BACKEND_COCOA,
    REN_WIN_BACKEND__COUNT
} Ren_WindowBackend;

typedef enum Ren_GfxBackend {
    REN_GFX_BACKEND_DEFAULT = 0,
    REN_GFX_BACKEND_GRAPIX_GDI,
    REN_GFX_BACKEND_GRAPIX_GL,
    REN_GFX_BACKEND_GRAPIX_DX9,
    REN_GFX_BACKEND_GRAPIX_VK,
    REN_GFX_BACKEND_SOFT_FB,   /* software framebuffer */
    REN_GFX_BACKEND__COUNT
} Ren_GfxBackend;

/* Descripción de ventana genérica */
typedef struct Ren_WindowDesc {
    const char *title;
    int         width;
    int         height;
    int         fullscreen; /* 0 = windowed, !=0 = fullscreen */
} Ren_WindowDesc;

/* Descripción de la capa de gráficos */
typedef struct Ren_GfxDesc {
    int vsync; /* 0/1 */
    int srgb;  /* 0/1 */

    /* Extensiones opcionales (si no las usas, se quedan en 0). */
    void *user_data;
    const void *ext;
} Ren_GfxDesc;

/* Parámetros de inicialización global */
typedef struct Ren_InitParams {
    Ren_WindowBackend win_backend;
    Ren_GfxBackend    gfx_backend;
    Ren_WindowDesc    win_desc;
    Ren_GfxDesc       gfx_desc;
} Ren_InitParams;

/* ------------------------------- API core -------------------------------- */

/* Crear / destruir instancia combinada (ventana + gfx)
 * - ren_create(...) conserva compatibilidad y devuelve NULL si falla.
 * - ren_create_ex(...) devuelve Ren_Result detallado.
 */
Ren_Instance *ren_create(const Ren_InitParams *params);
Ren_Result    ren_create_ex(const Ren_InitParams *params, Ren_Instance **out_inst);
void          ren_destroy(Ren_Instance *inst);

/* Consultas básicas */
Ren_Window    *ren_get_window   (Ren_Instance *inst);
Ren_GfxDevice *ren_get_gfx      (Ren_Instance *inst);
void           ren_get_client_size(Ren_Instance *inst,
                                   int *out_w, int *out_h);

/* Handle nativo (void*) — útil para binders/presenters */
void          *ren_get_native_window_handle(Ren_Instance *inst);

/* Estado global de error del último fallo en el thread (simple) */
Ren_Result     ren_get_last_error(void);
const char    *ren_result_to_string(Ren_Result r);

/* Ciclo de frame genérico */
void ren_begin_frame(Ren_Instance *inst);
void ren_clear      (Ren_Instance *inst, unsigned long argb);
void ren_end_frame  (Ren_Instance *inst);

/* Primitiva básica: rectángulo relleno (ARGB) */
void ren_draw_rect(Ren_Instance *inst,
                   int x, int y, int w, int h,
                   unsigned long argb);

/* ------------------------------ SOFT_FB ---------------------------------- */

typedef struct Ren_SoftFB_View {
    void *pixels_bgra; /* BGRA 8:8:8:8 */
    int   width;
    int   height;
    int   stride_bytes;
} Ren_SoftFB_View;

/* Devuelve REN_OK si el backend actual es SOFT_FB y hay view disponible. */
Ren_Result ren_softfb_get_view(Ren_Instance *inst, Ren_SoftFB_View *out_view);

#ifdef __cplusplus
}
#endif

#endif /* RENDIMENTAL_H */
