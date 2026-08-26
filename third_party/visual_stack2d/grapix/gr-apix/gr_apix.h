#ifndef GR_APIX_H
#define GR_APIX_H

/*
    gr-apix : API de render universal (C89 friendly)

    - Núcleo: cola de comandos + callback de backend (submit)
    - Backends: tú decides cómo traducir comandos a hardware/SDK.
    - Incluye un backend de referencia "software" (rasterizador simple) para pruebas.

    Nota sobre matrices (GR_CMD_SET_TRANSFORM):
      Se usa una matriz afín 2D en formato FIXED 16.16 (enteros escalados por 65536).

        [ m0 m2 m4 ]
        [ m1 m3 m5 ]

      Aplicación:
        x' = (m0*x + m2*y + m4) / 65536
        y' = (m1*x + m3*y + m5) / 65536

    Licencia:
      (No especificada en el paquete original. Añade tu licencia aquí.)
*/

#include <stddef.h> /* size_t */

#ifdef __cplusplus
extern "C" {
#endif

/* --- EXPORT / IMPORT --- */
#if defined(_WIN32) && defined(GR_APIX_BUILD_DLL)
#   define GR_APIX_API __declspec(dllexport)
#elif defined(_WIN32) && defined(GR_APIX_USE_DLL)
#   define GR_APIX_API __declspec(dllimport)
#else
#   define GR_APIX_API
#endif

/* --- VERSIÓN --- */
#define GR_APIX_VERSION_MAJOR 0
#define GR_APIX_VERSION_MINOR 3
#define GR_APIX_VERSION_PATCH 0
#define GR_APIX_VERSION_HEX   ((GR_APIX_VERSION_MAJOR<<16) | (GR_APIX_VERSION_MINOR<<8) | (GR_APIX_VERSION_PATCH))

/* --- FIXED 16.16 helpers --- */
#define GR_FIXED_SHIFT 16
#define GR_FIXED_ONE   ((gr_num)1 << GR_FIXED_SHIFT)
#define GR_FIXED_HALF  ((gr_num)1 << (GR_FIXED_SHIFT-1))

/* --- TIPOS NUMÉRICOS PORTABLES ---
   Si quieres otro tamaño (ej. int32), cambia aquí de forma global. */
typedef long gr_num;          /* entero general para coordenadas */
typedef unsigned long gr_unum;

/* --- TIPOS PEQUEÑOS --- */
typedef unsigned char gr_u8;
typedef signed char   gr_i8;

/* --- IDS DE RECURSOS --- */
typedef int GR_TexId;

/* --- RECT --- */
typedef struct GR_Rect {
    gr_num x, y, w, h;
} GR_Rect;

/* --- BACKEND FAMILY ---
   Define el "modelo" base de render del backend.
   Esto NO impone implementación, solo describe el tipo de hardware/pipeline. */
typedef enum {
    GR_BACKEND_FAMILY_UNKNOWN = 0,
    GR_BACKEND_FAMILY_FRAMEBUFFER = 1, /* raster a framebuffer (software o similar) */
    GR_BACKEND_FAMILY_TILE_PPU = 2,    /* PPU / tiles + sprites (NES/SNES/GB/MD...) */
    GR_BACKEND_FAMILY_POLY2D = 3       /* polígonos/triángulos 2D (PSX/DC/...) */
} GR_BackendFamily;

/* --- FALLBACK POLICY ---
   Qué hacer cuando el backend NO soporta algo. */
typedef enum {
    GR_FALLBACK_STRICT = 0,       /* error: GR_ERR_UNSUPPORTED */
    GR_FALLBACK_BEST_EFFORT = 1,  /* degradar/ignorar */
    GR_FALLBACK_AUTO = 2          /* best-effort + transformaciones automáticas "obvias" */
} GR_FallbackPolicy;

/* --- PIXEL FORMAT (texturas) ---
   Nota: el formato canónico recomendado es RGBA8888 con el mismo packing que GR_Color.value.
*/
typedef enum {
    GR_PIXFMT_RGBA8888 = 0, /* 32-bit: value = (A<<24)|(B<<16)|(G<<8)|(R) */
    GR_PIXFMT_RGB565   = 1, /* 16-bit: 5R 6G 5B */
    GR_PIXFMT_INDEX8   = 2  /* 8-bit indices (palette). Backend puede ignorar si no soporta. */
} GR_PixelFormat;

/* Bytes por pixel para el formato. Retorna 0 si el formato es desconocido/variable. */
GR_APIX_API int gr_pixfmt_bytes_per_pixel(int fmt);

/* --- CAPABILITIES ---
   El contrato por "familia" se expresa en caps. Un backend serio debe llenar esto. */
typedef struct GR_Caps {
    GR_BackendFamily family;

    int has_framebuffer;   /* 1 si puede escribir pixeles libremente */
    int has_tiles;         /* 1 si tiene tilemaps */
    int has_oam_sprites;   /* 1 si tiene sprites HW */

    int supports_textures; /* acepta GR_CMD_TEX_* y SPRITE con tex */
    int supports_text;     /* acepta GR_CMD_TEXT */
    int supports_scissor;  /* acepta GR_CMD_SET_SCISSOR */

    int supports_alpha;    /* GR_BLEND_ALPHA */
    int supports_additive; /* GR_BLEND_ADD */

    int supports_rotate;
    int supports_scale;
    int supports_affine;   /* transform 2x3 general */

    int max_colors;        /* 0=ilimitado; si >0 sugiere límite de paleta (on-screen) */
    int max_tex_w;
    int max_tex_h;

    int max_sprites;
    int max_sprites_per_scanline;

    int vram_upload_budget_bytes_per_frame; /* 0=desconocido/no aplica */

    int tile_w;
    int tile_h;
} GR_Caps;

/* Helpers para inicializar caps */
GR_APIX_API void gr_caps_init(GR_Caps *caps);
GR_APIX_API void gr_caps_make_framebuffer(GR_Caps *caps);
GR_APIX_API void gr_caps_make_tile_ppu(GR_Caps *caps);
GR_APIX_API void gr_caps_make_poly2d(GR_Caps *caps);

/* --- COLOR UNIVERSAL ---
   Convención recomendada para 'value' (ABGR 8:8:8:8):
     value = (A<<24) | (B<<16) | (G<<8) | (R)
   Esto coincide con COLORREF (BGR) de Win32 ignorando alpha y con los stubs existentes. */
typedef struct GR_Color {
    gr_unum value;
} GR_Color;

#define GR_COLOR_VALUE_RGBA(r,g,b,a) ((gr_unum)((((gr_unum)(a) & 0xFFu) << 24) | \
                                               (((gr_unum)(b) & 0xFFu) << 16) | \
                                               (((gr_unum)(g) & 0xFFu) << 8)  | \
                                               (((gr_unum)(r) & 0xFFu) << 0)))

#define GR_COLOR_R(c) ((gr_u8)((c).value & 0xFFu))
#define GR_COLOR_G(c) ((gr_u8)(((c).value >> 8) & 0xFFu))
#define GR_COLOR_B(c) ((gr_u8)(((c).value >> 16) & 0xFFu))
#define GR_COLOR_A(c) ((gr_u8)(((c).value >> 24) & 0xFFu))

/* --- VERTEX GENÉRICO --- */
typedef struct GR_Vertex {
    gr_num x, y, z;
    gr_num u, v;
    GR_Color color;
} GR_Vertex;

/* --- TIPOS DE COMANDOS --- */
typedef enum {
    GR_CMD_NOP = 0,

    /* draw */
    GR_CMD_PRIMITIVE,
    GR_CMD_SPRITE,
    GR_CMD_POLYGON,
    GR_CMD_TEXT,

    /* state */
    GR_CMD_CLEAR,
    GR_CMD_SET_LAYER,
    GR_CMD_SET_BLEND,
    GR_CMD_SET_TRANSFORM,
    GR_CMD_SET_SCISSOR,
    GR_CMD_CLEAR_SCISSOR,

    /* resources */
    GR_CMD_TEX_CREATE,
    GR_CMD_TEX_UPDATE,
    GR_CMD_TEX_DESTROY
} GR_CommandType;

/* --- PRIMITIVAS --- */
typedef enum {
    GR_PRIM_POINT = 0,
    GR_PRIM_LINE,
    GR_PRIM_RECT,
    GR_PRIM_TRI,
    GR_PRIM_QUAD,
    GR_PRIM_CIRCLE
} GR_PrimitiveType;

/* --- BLEND --- */
typedef enum {
    GR_BLEND_OPAQUE = 0,
    GR_BLEND_ALPHA  = 1,
    GR_BLEND_ADD    = 2
} GR_BlendMode;

/* --- SPRITE FLAGS (convenience) --- */
#define GR_SPRITE_FLIP_X 1
#define GR_SPRITE_FLIP_Y 2

/* --- COMANDOS RENDER UNIVERSALES --- */
typedef struct GR_Command {
    GR_CommandType type;
    union {
        struct { GR_PrimitiveType prim; GR_Vertex v[4]; int filled; } primitive;
        struct { GR_TexId tex_id; GR_Vertex v[4]; } sprite;
        struct { GR_Vertex *verts; int count; } polygon;
        struct { const char *text; gr_num x, y; GR_Color color; } text;

        struct { GR_Color color; } clear;
        struct { int layer; } layer;
        struct { int mode; } blend;
        struct { gr_num m[6]; } transform; /* 2D affine fixed 16.16 */

        struct { GR_Rect rect; } scissor;

        struct {
            GR_TexId tex_id;
            gr_num width;
            gr_num height;
            int format;          /* GR_PixelFormat */
            int stride_bytes;    /* 0 = tight */
            const void *pixels;  /* payload copiado al arena del contexto */
            size_t bytes;        /* tamaño del payload */
        } tex_create;

        struct {
            GR_TexId tex_id;
            gr_num x, y, w, h;
            int format;          /* GR_PixelFormat (opcional) */
            int stride_bytes;    /* stride del bloque fuente */
            const void *pixels;  /* payload copiado al arena del contexto */
            size_t bytes;        /* tamaño del payload */
        } tex_update;

        struct { GR_TexId tex_id; } tex_destroy;

    } data;
} GR_Command;

/* --- CONTEXTO RENDER --- */
typedef struct GR_Context GR_Context;

/* --- FUNCIÓN DE EMISIÓN (backend) --- */
typedef void (*GR_BackendSubmit)(void *user_data, const GR_Command *cmd);

/* --- FUNCIÓN OPCIONAL: CAPABILITIES --- */
typedef int (*GR_BackendGetCaps)(void *user_data, GR_Caps *out_caps);

/* --- RESULTADOS / ERRORES --- */
typedef enum {
    GR_OK = 0,
    GR_ERR_BAD_ARGUMENT = 1,
    GR_ERR_OUT_OF_MEMORY = 2,
    GR_ERR_OVERFLOW = 3,
    GR_ERR_UNSUPPORTED = 4
} GR_Result;

GR_APIX_API const char *gr_result_string(GR_Result r);

/* --- ALLOCATOR (opcional) --- */
typedef void *(*GR_AllocFn)(void *user, size_t size);
typedef void *(*GR_ReallocFn)(void *user, void *ptr, size_t size);
typedef void  (*GR_FreeFn)(void *user, void *ptr);

typedef struct GR_Allocator {
    void *user;
    GR_AllocFn alloc;
    GR_ReallocFn realloc;
    GR_FreeFn free;
} GR_Allocator;

/* Config extendida para crear un contexto robusto */
typedef struct GR_ContextConfig {
    gr_num width;
    gr_num height;

    GR_BackendSubmit submit;
    void *user_data;

    /* Opcional: el backend llena caps. Si es NULL, se usa un perfil framebuffer genérico. */
    GR_BackendGetCaps get_caps;

    /* Opcional: si caps != NULL, se copia y OVERRIDES get_caps. */
    const GR_Caps *caps;

    /* Política de fallback (default: GR_FALLBACK_AUTO) */
    GR_FallbackPolicy fallback_policy;

    int initial_cmd_capacity;        /* default 256 */
    size_t initial_arena_capacity;   /* default 4096 */

    GR_Allocator allocator;          /* si alloc==NULL, usa malloc/realloc/free */
} GR_ContextConfig;

/* --- CREAR / DESTRUIR --- */

/* Crear contexto (API legacy) */
GR_APIX_API GR_Context *gr_create_context(gr_num width, gr_num height, GR_BackendSubmit submit, void *user_data);

/* Crear contexto (config extendida) */
GR_APIX_API GR_Context *gr_create_context_ex(const GR_ContextConfig *cfg);

/* Liberar */
GR_APIX_API void gr_destroy_context(GR_Context *ctx);

/* --- INTROSPECCIÓN / ESTADO --- */
GR_APIX_API gr_num gr_context_width(const GR_Context *ctx);
GR_APIX_API gr_num gr_context_height(const GR_Context *ctx);

GR_APIX_API GR_Result gr_last_error(const GR_Context *ctx);
GR_APIX_API void gr_clear_error(GR_Context *ctx);

/* Cambiar backend en caliente (legacy) */
GR_APIX_API GR_Result gr_context_set_backend(GR_Context *ctx, GR_BackendSubmit submit, void *user_data);

/* Cambiar backend + caps (nuevo) */
GR_APIX_API GR_Result gr_context_set_backend_ex(GR_Context *ctx, GR_BackendSubmit submit, void *user_data, GR_BackendGetCaps get_caps, const GR_Caps *caps_override);

/* Caps */
GR_APIX_API GR_Result gr_get_caps(const GR_Context *ctx, GR_Caps *out_caps);
GR_APIX_API GR_Result gr_context_set_caps(GR_Context *ctx, const GR_Caps *caps);
GR_APIX_API GR_Result gr_refresh_caps(GR_Context *ctx);

/* Fallback policy */
GR_APIX_API GR_FallbackPolicy gr_get_fallback_policy(const GR_Context *ctx);
GR_APIX_API GR_Result gr_set_fallback_policy(GR_Context *ctx, GR_FallbackPolicy p);

/* Reservas (para evitar reallocs en tiempo real) */
GR_APIX_API GR_Result gr_reserve_commands(GR_Context *ctx, int additional_cmds);
GR_APIX_API GR_Result gr_reserve_arena(GR_Context *ctx, size_t additional_bytes);

/* --- API DE COMANDOS --- */

/* Encolar CLEAR */
GR_APIX_API void gr_clear(GR_Context *ctx, GR_Color color);

/* Encolar comando arbitrario (primitive/sprite/polygon/text/...) */
GR_APIX_API void gr_draw_primitive(GR_Context *ctx, const GR_Command *cmd);

/* Presentar: envía todos los comandos al backend y limpia la cola */
GR_APIX_API void gr_present(GR_Context *ctx);

/* Versión con resultado (útil si quieres checkear OOM / unsupported) */
GR_APIX_API GR_Result gr_submit_command(GR_Context *ctx, const GR_Command *cmd);

/* --- CONVENIENCE: state --- */
GR_APIX_API GR_Result gr_set_layer(GR_Context *ctx, int layer);
GR_APIX_API GR_Result gr_set_blend(GR_Context *ctx, int mode);
GR_APIX_API GR_Result gr_set_transform(GR_Context *ctx, const gr_num m[6]);

/* Scissor (Tier 1) */
GR_APIX_API GR_Result gr_set_scissor(GR_Context *ctx, gr_num x, gr_num y, gr_num w, gr_num h);
GR_APIX_API GR_Result gr_clear_scissor(GR_Context *ctx);

/* --- RECURSOS: TEXTURAS --- */
GR_APIX_API GR_TexId gr_tex_create(GR_Context *ctx, gr_num width, gr_num height, int format, const void *pixels, int stride_bytes);
GR_APIX_API GR_Result gr_tex_update(GR_Context *ctx, GR_TexId tex_id, gr_num x, gr_num y, gr_num w, gr_num h, int format, const void *pixels, int stride_bytes);
GR_APIX_API GR_Result gr_tex_destroy(GR_Context *ctx, GR_TexId tex_id);

/* --- HELPERS DE MATRIZ FIXED 16.16 --- */
GR_APIX_API void gr_transform_identity(gr_num m[6]);
GR_APIX_API void gr_transform_translate(gr_num m[6], gr_num tx, gr_num ty);
GR_APIX_API void gr_transform_scale(gr_num m[6], double sx, double sy);
GR_APIX_API void gr_transform_rotate(gr_num m[6], double radians);
GR_APIX_API void gr_transform_mul(gr_num out[6], const gr_num a[6], const gr_num b[6]); /* out = a*b */

/* --- Dibujo inmediato (construye comandos internamente) --- */
GR_APIX_API GR_Result gr_draw_line(GR_Context *ctx, gr_num x0, gr_num y0, gr_num x1, gr_num y1, GR_Color color);
GR_APIX_API GR_Result gr_draw_rect(GR_Context *ctx, gr_num x, gr_num y, gr_num w, gr_num h, GR_Color color);
GR_APIX_API GR_Result gr_fill_rect(GR_Context *ctx, gr_num x, gr_num y, gr_num w, gr_num h, GR_Color color);
GR_APIX_API GR_Result gr_draw_circle(GR_Context *ctx, gr_num cx, gr_num cy, gr_num r, GR_Color color);
GR_APIX_API GR_Result gr_fill_circle(GR_Context *ctx, gr_num cx, gr_num cy, gr_num r, GR_Color color);

/* Polígono (copia robusta de los vértices al 'arena' interno) */
GR_APIX_API GR_Result gr_draw_polygon(GR_Context *ctx, const GR_Vertex *verts, int count);

/* Texto (copia robusta del string al 'arena' interno) */
GR_APIX_API GR_Result gr_draw_text(GR_Context *ctx, const char *text, gr_num x, gr_num y, GR_Color color);

/* Sprite helper (Tier 0+):
   - dst_* en pixeles
   - src_* en "texel units" (pixeles del atlas)
   - flags: GR_SPRITE_FLIP_X / GR_SPRITE_FLIP_Y
*/
GR_APIX_API GR_Result gr_draw_sprite_ex(
    GR_Context *ctx, GR_TexId tex_id,
    gr_num dst_x, gr_num dst_y, gr_num dst_w, gr_num dst_h,
    gr_num src_x, gr_num src_y, gr_num src_w, gr_num src_h,
    GR_Color tint, int flags);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* GR_APIX_H */
