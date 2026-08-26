#ifndef GR_BACKEND_PORTABLE_H
#define GR_BACKEND_PORTABLE_H

/*
    Backends portables (compilan en cualquier plataforma)

    - gr_backend_null(): no-op (útil para tests / headless)
    - gr_backend_sw(): rasterizador software simple hacia un framebuffer en memoria

    Nota:
      Este backend software ahora soporta:
        - texturas (GR_CMD_TEX_*)
        - sprites texturizados (GR_CMD_SPRITE)
        - scissor (GR_CMD_SET_SCISSOR / CLEAR)
        - blend (opaque/alpha/add)
        - transform afín 2D (FIXED 16.16)
*/

#include "../../../gr_apix.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---------- NULL backend ---------- */
GR_APIX_API GR_BackendSubmit gr_backend_null(void);
GR_APIX_API int gr_null_backend_get_caps(void *user_data, GR_Caps *out_caps);

/* ---------- SOFTWARE backend ---------- */
typedef struct GR_SWTexture {
    GR_TexId id;

    gr_num width;
    gr_num height;

    int format;       /* GR_PixelFormat */
    int stride_bytes; /* bytes por fila */

    unsigned char *data; /* owned */
} GR_SWTexture;

typedef struct GR_SWBackend {
    gr_num width;
    gr_num height;

    /* Framebuffer destino.
       - pixels: arreglo lineal de tamaño >= stride*height
       - stride: ancho en "pixels" (no en bytes). Si stride==0, usa width. */
    gr_unum *pixels;
    int stride;

    /* Estado */
    int blend_mode;          /* GR_BlendMode */
    gr_num transform[6];     /* FIXED 16.16 */
    int transform_enabled;

    /* Scissor */
    int scissor_enabled;
    GR_Rect scissor;

    /* Texturas (almacenadas en RAM) */
    GR_SWTexture *textures;
    int tex_count;
    int tex_capacity;

} GR_SWBackend;

GR_APIX_API void gr_sw_backend_init(GR_SWBackend *sw, gr_num width, gr_num height, gr_unum *pixels, int stride);
GR_APIX_API void gr_sw_backend_set_target(GR_SWBackend *sw, gr_unum *pixels, int stride);

/* Libera recursos internos (texturas). No toca el framebuffer. */
GR_APIX_API void gr_sw_backend_shutdown(GR_SWBackend *sw);

/* Callback para gr_create_context(...). user_data debe ser (GR_SWBackend*) */
GR_APIX_API GR_BackendSubmit gr_backend_sw(void);
GR_APIX_API int gr_sw_backend_get_caps(void *user_data, GR_Caps *out_caps);

/* Dump a PPM (P6). Retorna 1 si ok, 0 si falla */
GR_APIX_API int gr_sw_write_ppm(const GR_SWBackend *sw, const char *path);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* GR_BACKEND_PORTABLE_H */
