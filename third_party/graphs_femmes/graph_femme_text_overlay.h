#ifndef GRAPH_FEMME_TEXT_OVERLAY_H
#define GRAPH_FEMME_TEXT_OVERLAY_H

/* graph_femme_text_overlay.h
 *
 * Overlay de texto multi-línea, agnóstico al backend, en C89 puro.
 *
 * Objetivos:
 *  - Sin memoria dinámica.
 *  - Sin dependencia de libm.
 *  - Apto para hardware limitado.
 *  - Texto externo; el caller conserva la vida de la cadena.
 *
 * Notas:
 *  - Soporta líneas separadas por '\n'.
 *  - Conserva una línea vacía final si la cadena termina en '\n'.
 *  - 'duration_ms == 0' significa infinito.
 *  - El tiempo se maneja con inicio + duración para tolerar wraparound.
 *  - Opcionalmente puede cachear layout por runtime.
 *  - Opcionalmente puede medir anchos con una LUT de 256 glifos.
 */

#ifndef TEXTOVERLAY_ENABLE_BOX
#define TEXTOVERLAY_ENABLE_BOX 1
#endif

#ifndef TEXTOVERLAY_ENABLE_CLAMP
#define TEXTOVERLAY_ENABLE_CLAMP 1
#endif

#ifndef TEXTOVERLAY_ENABLE_SYSTEM
#define TEXTOVERLAY_ENABLE_SYSTEM 1
#endif

#ifndef TEXTOVERLAY_ENABLE_TEXT_ALIGN
#define TEXTOVERLAY_ENABLE_TEXT_ALIGN 1
#endif

#ifndef TEXTOVERLAY_ENABLE_MEASURE_TEXT
#define TEXTOVERLAY_ENABLE_MEASURE_TEXT 1
#endif

#ifndef TEXTOVERLAY_ENABLE_RUNTIME_CACHE
#define TEXTOVERLAY_ENABLE_RUNTIME_CACHE 1
#endif

#ifndef TEXTOVERLAY_ENABLE_GLYPH_LUT
#define TEXTOVERLAY_ENABLE_GLYPH_LUT 1
#endif

#ifndef TEXTOVERLAY_CACHE_MAX_LINES
#define TEXTOVERLAY_CACHE_MAX_LINES 8
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define TEXTOVERLAY_VERSION_MAJOR 3
#define TEXTOVERLAY_VERSION_MINOR 0
#define TEXTOVERLAY_VERSION_PATCH 0

#define TEXTOVERLAY_INVALID_HANDLE (-1)

/* Tiempo en milisegundos usado por el runtime */
typedef unsigned long TextOverlayTimeMs;

/* Posición vertical del bloque de texto dentro del viewport */
typedef enum TextOverlayPos {
    TEXT_OVERLAY_POS_TOP    = 0,
    TEXT_OVERLAY_POS_CENTER = 1,
    TEXT_OVERLAY_POS_BOTTOM = 2
} TextOverlayPos;

/* Alineación horizontal */
typedef enum TextOverlayAlignH {
    TEXT_OVERLAY_ALIGN_INHERIT = -1,
    TEXT_OVERLAY_ALIGN_LEFT    = 0,
    TEXT_OVERLAY_ALIGN_CENTER  = 1,
    TEXT_OVERLAY_ALIGN_RIGHT   = 2
} TextOverlayAlignH;

/* Color RGBA simple */
typedef struct TextOverlayColor {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
} TextOverlayColor;

/* Punto entero 2D */
typedef struct TextOverlayPoint {
    int x;
    int y;
} TextOverlayPoint;

/* Configuración visual */
typedef struct TextOverlayConfig {
    int enabled;

    /* Tamaño lógico del texto. El backend decide cómo interpretarlo. */
    int size;

    /* Padding interno del bloque. Afecta también si no se dibuja caja. */
    int pad;

    /* Separación vertical entre líneas. Se fuerza a >= 0. */
    int line_spacing;

    /* Alineación del bloque completo dentro del viewport */
    TextOverlayPos    pos;
    TextOverlayAlignH align_h;

    /* Alineación del texto dentro del bloque.
     * Si vale TEXT_OVERLAY_ALIGN_INHERIT, hereda align_h.
     * Si TEXTOVERLAY_ENABLE_TEXT_ALIGN == 0, se trata como LEFT. */
    TextOverlayAlignH text_align_h;

    /* Offset extra aplicado al bloque final */
    TextOverlayPoint offset;

    /* Márgenes de seguridad respecto al viewport.
     * Se fuerzan a >= 0. */
    int screen_margin_x;
    int screen_margin_y;

    /* Si vale 1, intenta mantener el bloque dentro del viewport.
     * Es un clamp simple de posición; no hace clipping geométrico.
     * Si TEXTOVERLAY_ENABLE_CLAMP == 0, se ignora. */
    int clamp_to_viewport;

    /* Caja opcional.
     * Si TEXTOVERLAY_ENABLE_BOX == 0, se ignora. */
    int              draw_box;
    TextOverlayPoint shadow_offset;
    TextOverlayColor bg_color;
    TextOverlayColor shadow_color;

    /* Color del texto */
    TextOverlayColor text_color;

    /* Fallbacks cuando NO existe measure_text o cuando una línea vacía
     * necesita altura visible. Si alguno es <= 0 se usa 'size', y si size
     * también es <= 0 se usa 8. */
    int fallback_char_w;
    int fallback_char_h;

    /* Si vale 1, jamás usa measure_text aunque exista callback.
     * Pensado para fuentes monoespaciadas y hardware muy limitado. */
    int use_fallback_metrics;

#if TEXTOVERLAY_ENABLE_GLYPH_LUT
    /* Si vale 1 y glyph_width_lut != 0, mide anchos con una LUT de 256
     * entradas. Tiene prioridad sobre measure_text y sobre el ancho fijo.
     * La altura sigue viniendo de fallback_char_h. */
    int use_glyph_width_lut;
    const unsigned char *glyph_width_lut;
#endif

#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
    /* Si vale 1, permite cachear layout en el runtime.
     * Ahorra CPU por frame a cambio de más RAM por instancia. */
    int use_runtime_cache;
#endif
} TextOverlayConfig;

#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE && (TEXTOVERLAY_CACHE_MAX_LINES > 0)
typedef struct TextOverlayCacheLine {
    unsigned short start_off;
    unsigned short len;
    unsigned short w;
    unsigned short h;
} TextOverlayCacheLine;
#endif

/* Estado mínimo del overlay */
typedef struct TextOverlayRuntime {
    const char        *text;
    TextOverlayTimeMs  start_ms;
    TextOverlayTimeMs  duration_ms; /* 0 = infinito */

#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
    int                cache_valid;
    int                cache_mode;
    int                cache_line_count;
    int                cache_lines_complete;
    int                cache_block_w;
    int                cache_block_h;
    int                cache_size;
    int                cache_line_spacing;
    int                cache_fallback_char_w;
    int                cache_fallback_char_h;
    const char        *cache_text;
    const void        *cache_backend_user_data;
    void (*cache_measure_text)(
        void *user_data,
        const char *text,
        int len,
        int size,
        int *out_w,
        int *out_h
    );
#if TEXTOVERLAY_ENABLE_GLYPH_LUT
    const unsigned char *cache_glyph_width_lut;
#endif
#if TEXTOVERLAY_CACHE_MAX_LINES > 0
    TextOverlayCacheLine cache_lines[TEXTOVERLAY_CACHE_MAX_LINES];
#endif
#endif
} TextOverlayRuntime;

/* Backend de render implementado por el usuario */
typedef struct TextOverlayBackend {
    void *user_data;

    /* Opcional */
    void (*draw_filled_rect)(
        void *user_data,
        int x, int y, int w, int h,
        TextOverlayColor color
    );

    /* Obligatoria */
    void (*draw_text)(
        void *user_data,
        const char *text,
        int len,
        int x,
        int y,
        int size,
        TextOverlayColor color
    );

    /* Opcional. Si TEXTOVERLAY_ENABLE_MEASURE_TEXT == 0, se ignora. */
    void (*measure_text)(
        void *user_data,
        const char *text,
        int len,
        int size,
        int *out_w,
        int *out_h
    );
} TextOverlayBackend;

/* Defaults conservadores para hardware limitado */
void textoverlay_config_default(TextOverlayConfig *cfg);

/* Inicializa runtime sin texto activo */
void textoverlay_runtime_init(TextOverlayRuntime *rt);

#if TEXTOVERLAY_ENABLE_RUNTIME_CACHE
/* Invalida el cache del runtime. Útil si mutas el texto in-place. */
void textoverlay_runtime_invalidate_cache(TextOverlayRuntime *rt);
#endif

/* Activa el texto por 'duration_ms' ms. Si duration_ms == 0 es infinito. */
void textoverlay_show(
    TextOverlayRuntime *rt,
    const char *text,
    TextOverlayTimeMs now_ms,
    TextOverlayTimeMs duration_ms
);

/* Limpia inmediatamente el overlay */
void textoverlay_clear(TextOverlayRuntime *rt);

/* Devuelve 1 si el overlay sigue activo en 'now_ms', 0 en otro caso */
int textoverlay_is_active(
    const TextOverlayRuntime *rt,
    TextOverlayTimeMs now_ms
);

/* Mide el bloque multi-línea sin contar padding ni caja */
void textoverlay_measure_block(
    const TextOverlayBackend *backend,
    const char *text,
    const TextOverlayConfig *cfg,
    int *out_block_w,
    int *out_block_h
);

/* Dibuja un overlay individual si está activo */
void textoverlay_draw(
    const TextOverlayBackend *backend,
    TextOverlayRuntime *rt,
    int width,
    int height,
    const TextOverlayConfig *cfg,
    TextOverlayTimeMs now_ms
);

#if TEXTOVERLAY_ENABLE_SYSTEM
/* ----------------------------------------------------------------------
 * Sistema opcional de overlays sobre un arreglo estático externo.
 * ---------------------------------------------------------------------- */

typedef struct TextOverlayInstance {
    TextOverlayRuntime rt;
    TextOverlayConfig  cfg;
    int                in_use;
} TextOverlayInstance;

typedef struct TextOverlaySystem {
    TextOverlayInstance *instances;
    int                  max_instances;
    int                  next_alloc_hint;
} TextOverlaySystem;

void textoverlay_system_init(
    TextOverlaySystem *sys,
    TextOverlayInstance *instances,
    int max_instances
);

int textoverlay_system_alloc(TextOverlaySystem *sys);

void textoverlay_system_free(
    TextOverlaySystem *sys,
    int handle
);

TextOverlayConfig *textoverlay_system_get_config(
    TextOverlaySystem *sys,
    int handle
);

TextOverlayRuntime *textoverlay_system_get_runtime(
    TextOverlaySystem *sys,
    int handle
);

int textoverlay_system_show_text(
    TextOverlaySystem *sys,
    int handle,
    const char *text,
    TextOverlayTimeMs now_ms,
    TextOverlayTimeMs duration_ms
);

int textoverlay_system_clear(
    TextOverlaySystem *sys,
    int handle
);

void textoverlay_system_clear_all(TextOverlaySystem *sys);

void textoverlay_system_draw(
    const TextOverlayBackend *backend,
    TextOverlaySystem *sys,
    int width,
    int height,
    TextOverlayTimeMs now_ms
);
#endif

#ifdef __cplusplus
}
#endif

#endif /* GRAPH_FEMME_TEXT_OVERLAY_H */
