/* graphic_receival.h
 *
 * Graphic Receival (GRX)
 *
 * Capa de orquestación de gráficos:
 *  - Recibe información gráfica del "world" (engine, IA, otro sistema).
 *  - Alinea los backends internos (ej. gr-apix, rendimental, hostaile, etc.).
 *  - Replica la "pintura completa" en un lienzo (ventana PC o framebuffer de consola),
 *    respetando las limitaciones configuradas (NES, SNES, Xbox360, etc.).
 *
 * Este header solo define:
 *  - Flags de configuración de plataforma y backend.
 *  - Tipos abstractos de surface / contexto.
 *  - API para crear, configurar y ejecutar frames.
 *
 * La implementación concreta de:
 *  - backends gráficos (OpenGL, DirectX, Vulkan, GDI, SNES, etc.)
 *  - integración con libs como gr-apix / rendimental / hostaile
 * se hace en el .c correspondiente.
 */

#ifndef GRAPHIC_RECEIVAL_H
#define GRAPHIC_RECEIVAL_H

#ifdef __cplusplus
extern "C" {
#endif

/* --------------------------------------------------------------------------
 *  Versión
 * -------------------------------------------------------------------------- */

#define GRX_VERSION_MAJOR 0
#define GRX_VERSION_MINOR 1
#define GRX_VERSION_PATCH 0

/* --------------------------------------------------------------------------
 *  Tipos forward
 * -------------------------------------------------------------------------- */

typedef struct GRX_Context GRX_Context;
typedef struct GRX_Surface GRX_Surface;

/* --------------------------------------------------------------------------
 *  Resultados / errores genéricos
 * -------------------------------------------------------------------------- */

typedef enum GRX_Result {
    GRX_OK = 0,
    GRX_ERR_UNKNOWN,
    GRX_ERR_INVALID_ARG,
    GRX_ERR_UNSUPPORTED,
    GRX_ERR_BACKEND_FAILURE,
    GRX_ERR_NOT_INITIALIZED,
    GRX_ERR_OUT_OF_MEMORY
} GRX_Result;

/* --------------------------------------------------------------------------
 *  Clasificación de destino (PC vs Consola)
 * -------------------------------------------------------------------------- */

typedef enum GRX_RenderMode {
    GRX_RENDER_MODE_PC = 0,
    GRX_RENDER_MODE_CONSOLE
} GRX_RenderMode;

/* --------------------------------------------------------------------------
 *  Sistemas Operativos
 * -------------------------------------------------------------------------- */

typedef enum GRX_OS {
    GRX_OS_NONE = 0,   /* para consolas "puras" tipo NES/SNES/etc. */

    GRX_OS_WINDOWS,
    GRX_OS_LINUX,
    GRX_OS_MACOS,

    /* Opcionales para consolas "modernas" con OS propio */
    GRX_OS_XBOX,
    GRX_OS_PLAYSTATION,
    GRX_OS_NINTENDO
} GRX_OS;

/* --------------------------------------------------------------------------
 *  Arquitecturas
 * -------------------------------------------------------------------------- */

typedef enum GRX_Arch {
    GRX_ARCH_UNKNOWN = 0,

    GRX_ARCH_X86,
    GRX_ARCH_X64,

    GRX_ARCH_ARM32,
    GRX_ARCH_ARM64,

    GRX_ARCH_PPC32,   /* PowerPC 32-bit (ej. GameCube, Wii) */
    GRX_ARCH_PPC64    /* PowerPC 64-bit (ej. Xbox360, PS3-like) */
} GRX_Arch;

/* --------------------------------------------------------------------------
 *  Backend gráfico de PC
 * -------------------------------------------------------------------------- */

typedef enum GRX_PcGfxLib {
    GRX_PC_GFX_NONE = 0,   /* cuando no aplica (ej. render consola) */

    GRX_PC_GFX_OPENGL,     /* OpenGL (versión concreta se decide en la impl.) */
    GRX_PC_GFX_DIRECTX9,
    GRX_PC_GFX_DIRECTX11,  /* útil para targets tipo Xbox360/PC moderno */
    GRX_PC_GFX_VULKAN,
    GRX_PC_GFX_GDI         /* software / blitter simple */
} GRX_PcGfxLib;

/* --------------------------------------------------------------------------
 *  Tipo de consola / pipeline "no PC"
 * -------------------------------------------------------------------------- */

typedef enum GRX_ConsoleType {
    GRX_CONSOLE_NONE = 0,  /* cuando el modo PC está activo */

    GRX_CONSOLE_NES,
    GRX_CONSOLE_SNES,
    GRX_CONSOLE_N64,
    GRX_CONSOLE_GAMECUBE,
    GRX_CONSOLE_WII,
    GRX_CONSOLE_PSX,
    GRX_CONSOLE_PS2,
    GRX_CONSOLE_DREAMCAST,
    GRX_CONSOLE_XBOX,
    GRX_CONSOLE_XBOX360,

    GRX_CONSOLE_GENERIC_TILE,       /* pipeline basado en tiles/sprites genérico */
    GRX_CONSOLE_GENERIC_FRAMEBUFFER /* framebuffer plano genérico */
} GRX_ConsoleType;

/* --------------------------------------------------------------------------
 *  Formato de color lógico
 *  (cómo se entiende la "pintura" antes de mapearla al backend real)
 * -------------------------------------------------------------------------- */

typedef enum GRX_ColorFormat {
    GRX_COLOR_UNKNOWN = 0,

    /* Indexados tipo retro */
    GRX_COLOR_INDEXED_2BPP,  /* 4 colores */
    GRX_COLOR_INDEXED_4BPP,  /* 16 colores (SNES, etc.) */
    GRX_COLOR_INDEXED_8BPP,  /* 256 colores */

    /* RGB / RGBA clásicos de PC */
    GRX_COLOR_RGB_555,
    GRX_COLOR_RGB_565,
    GRX_COLOR_RGBA_4444,
    GRX_COLOR_RGBA_8888,

    /* Opcionales para targets más potentes */
    GRX_COLOR_RGBA_1010102,
    GRX_COLOR_RGBA_FLOAT16
} GRX_ColorFormat;

/* --------------------------------------------------------------------------
 *  Feature flags (bitmask)
 *  Indicadores de capacidades del dispositivo / pipeline.
 * -------------------------------------------------------------------------- */

typedef enum GRX_FeatureBits {
    GRX_FEATURE_TILED_BACKGROUND = 1 << 0,  /* fondos por tiles (NES/SNES) */
    GRX_FEATURE_SPRITES           = 1 << 1, /* sprites por hardware */
    GRX_FEATURE_PALETTE_BANKS     = 1 << 2, /* bancos de paleta / color indexado */
    GRX_FEATURE_DEPTH_BUFFER      = 1 << 3,
    GRX_FEATURE_STENCIL_BUFFER    = 1 << 4,
    GRX_FEATURE_SHADERS           = 1 << 5, /* shaders programables (HLSL/GLSL/etc.) */
    GRX_FEATURE_MULTIPLE_RTS      = 1 << 6, /* multiple render targets */
    GRX_FEATURE_TEXTURE_FILTERING = 1 << 7  /* filtrado linear, etc. */
} GRX_FeatureBits;

/* --------------------------------------------------------------------------
 *  Límites lógicos del dispositivo / pipeline
 *  (pueden venir del backend real o ser forzados por config)
 * -------------------------------------------------------------------------- */

typedef struct GRX_Limits {
    int  max_sprites;        /* -1 = desconocido / ilimitado lógico */
    int  max_texture_size;   /* lado máximo de textura en pixels (-1 = n/a) */
    int  max_render_targets; /* nº máximo de RTs (-1 = n/a) */

    int  vram_kb;            /* VRAM aprox en KB (-1 = desconocido) */
    int  max_palette_entries;/* nº máximo de entradas de paleta (-1 = n/a) */

    float target_fps_min;    /* rango de FPS soportado (ej. NES fixed 60) */
    float target_fps_max;
} GRX_Limits;

/* --------------------------------------------------------------------------
 *  Descripción de capacidades resultantes del contexto
 *  (lo que queda después de mezclar: backend real + limits forzados)
 * -------------------------------------------------------------------------- */

typedef struct GRX_DeviceCaps {
    int             logical_width;
    int             logical_height;
    GRX_ColorFormat logical_color_format;

    GRX_Limits      limits;
    unsigned int    features_mask; /* OR de GRX_FeatureBits */

    /* Campo libre para la implementación (puede quedar a 0) */
    unsigned int    reserved[4];
} GRX_DeviceCaps;

/* --------------------------------------------------------------------------
 *  Surface / Lienzo abstracto
 *  (ventana PC, framebuffer de consola, etc.)
 *
 *  Este surface se crea FUERA de GRX (por ejemplo usando hwnd_core,
 *  windows.h puro, SDL, o un framebuffer de emulador), y se entrega a GRX
 *  para que lo use como destino de renderizado.
 * -------------------------------------------------------------------------- */

typedef struct GRX_SurfaceVTable {
    /* Obtiene el tamaño actual del surface en pixels físicos */
    void (*get_size)(GRX_Surface *s, int *out_w, int *out_h);

    /* Inicio/fin de frame físico (opcional, pueden ser NULL) */
    void (*begin_frame)(GRX_Surface *s);
    void (*end_frame)(GRX_Surface *s);

    /* Presentar el backbuffer (swap/present/blit) */
    void (*present)(GRX_Surface *s);

    /* Para PC backends tipo GL/DX: hacer contexto current/activo (opcional) */
    void (*make_current)(GRX_Surface *s);
} GRX_SurfaceVTable;

struct GRX_Surface {
    void *user;                       /* puntero a datos específicos (HWND/HDC/HGLRC, device DX, VRAM, etc.) */
    const GRX_SurfaceVTable *vt;      /* tabla de funciones para operar el surface */
};

/* --------------------------------------------------------------------------
 *  Configuración principal de Graphic Receival
 * -------------------------------------------------------------------------- */

typedef struct GRX_Config {
    /* ¿Estoy ruteando a PC o a una consola? */
    GRX_RenderMode  render_mode;      /* PC vs Consola */

    /* Backend gráfico cuando el destino es PC */
    GRX_PcGfxLib    pc_gfx;           /* OpenGL, DirectX9, Vulkan, GDI, etc. */

    /* Tipo de consola/pipeline cuando render_mode == GRX_RENDER_MODE_CONSOLE */
    GRX_ConsoleType console_type;     /* NES, SNES, Dreamcast, Xbox360, etc. */

    /* Plataforma / arquitectura física (PC o consola) */
    GRX_OS          os;
    GRX_Arch        arch;
    int             bits;             /* 16, 32, 64... (informativo) */

    /* Resolución lógica del "mundo" (donde se pinta originalmente) */
    int             logical_width;    /* ej. 256 para SNES, 640 para PC low-res */
    int             logical_height;   /* ej. 224 para SNES, 360 para PC low-res */

    /* Aspect ratio físico esperado (informativo, ayuda a letterbox/pillarbox) */
    int             aspect_x;         /* ej. 16 */
    int             aspect_y;         /* ej. 9 */

    /* Color lógico de trabajo */
    GRX_ColorFormat logical_color_format;

    /* FPS objetivo (ej. 60, 30, 50, etc.) */
    float           target_fps;

    /* VSync deseado (0 = off, !=0 = on si el backend lo soporta) */
    int             vsync_enabled;

    /* Máscara de features que se quieren forzar / simular.
     * Si es 0, el backend puede rellenar según la plataforma.
     * Si no es 0, se usa para *recortar* lo que el backend soporte.
     */
    unsigned int    forced_features_mask;

    /* Límites opcionales forzados por el usuario.
     * Si use_forced_limits != 0, estos límites recortan los del backend.
     */
    int             use_forced_limits;
    GRX_Limits      forced_limits;

    /* Flags de integración interna: estos NO obligan a usar librerías específicas,
     * sólo indican la intención. La implementación real decidirá cómo mapearlos. */
    int             use_gr_apix;      /* 0/1: se integrará un contexto gr-apix */
    int             use_rendimental;  /* 0/1: se integrará rendimental/render_pc/render_console */
    int             use_hostaile;     /* 0/1: se integrará hostaile como loop/tiempo/eventos */

    /* Campo libre para extensiones del usuario o del backend */
    void           *user_data;
    unsigned int    user_flags;
} GRX_Config;

/* --------------------------------------------------------------------------
 *  Callbacks de world / frame
 * -------------------------------------------------------------------------- */

/* Callback de frame del mundo:
 *
 *  - ctx: contexto GRX (desde el que se puede obtener el "contexto gráfico"
 *         interno con APIs específicas de la implementación).
 *  - user_data: puntero que se pasó a grx_run_frame / grx_main_loop.
 *
 * Este callback se llama una vez por frame lógico. Dentro de él, el usuario
 * es libre de emitir comandos gráficos sobre la capa integrada (gr-apix,
 * rendimental, etc.), usando funciones que expondrá la implementación .c.
 */
typedef void (*GRX_FrameCallback)(GRX_Context *ctx, void *user_data);

/* --------------------------------------------------------------------------
 *  API de inicialización / destrucción
 * -------------------------------------------------------------------------- */

/* Inicializa una configuración con valores por defecto razonables
 * (PC, Windows, x64, OpenGL, 640x360, 60fps, RGBA8888, etc.)
 * El usuario puede modificar después los campos que desee.
 */
void grx_config_init(GRX_Config *cfg);

/* Crea un contexto Graphic Receival sobre un surface dado.
 *
 *  - cfg:      configuración de flags / límites / backend.
 *  - surface:  lienzo de destino (ventana PC, framebuffer consola, etc.).
 *  - out_ctx:  contexto resultante (devuelto si GRX_OK).
 */
GRX_Result grx_create(const GRX_Config *cfg,
                      const GRX_Surface *surface,
                      GRX_Context **out_ctx);

/* Libera el contexto y cualquier recurso asociado. */
void grx_destroy(GRX_Context *ctx);

/* Cambia el surface asociado al contexto (por ejemplo, al recrear ventana). */
GRX_Result grx_set_surface(GRX_Context *ctx,
                           const GRX_Surface *surface);

/* Obtiene el surface actualmente asociado. */
const GRX_Surface *grx_get_surface(const GRX_Context *ctx);

/* --------------------------------------------------------------------------
 *  Consulta de capacidades / estado
 * -------------------------------------------------------------------------- */

/* Obtiene las capacidades efectivas del dispositivo/pipeline, después de
 * mezclar la plataforma real con los límites y flags forzados por el usuario.
 */
GRX_Result grx_get_device_caps(GRX_Context *ctx,
                               GRX_DeviceCaps *out_caps);

/* Devuelve la configuración original (copia) usada al crear el contexto. */
GRX_Result grx_get_config(const GRX_Context *ctx,
                          GRX_Config *out_cfg);

/* --------------------------------------------------------------------------
 *  Ciclo de frame (nivel alto)
 * -------------------------------------------------------------------------- */

/* Ejecuta un frame:
 *
 *  1) Sincroniza surface (begin_frame / make_current).
 *  2) Llama al callback del mundo (frame_cb).
 *  3) Ejecuta el pipeline interno para pintar la "pintura" en el surface.
 *  4) Presenta el resultado (present / end_frame).
 */
GRX_Result grx_run_frame(GRX_Context *ctx,
                         GRX_FrameCallback frame_cb,
                         void *user_data);

/* Helpers de nivel algo más bajo, por si el usuario quiere controlar
 * begin/end/present manualmente alrededor de su lógica.
 */

/* Marca el inicio de un frame */
GRX_Result grx_begin_frame(GRX_Context *ctx);

/* Marca el final de un frame y presenta en el surface */
GRX_Result grx_end_frame(GRX_Context *ctx);

/* --------------------------------------------------------------------------
 *  Hooks de integración interna (punteros "user" gráficos)
 * -------------------------------------------------------------------------- */

/* Dependiendo de cómo se implemente GRX, el contexto puede mantener
 * punteros internos hacia:
 *  - un GR_Context* (gr-apix)
 *  - un Ren_Instance* (rendimental)
 *  - un Host_Window* o similar (hostaile)
 *
 * Estas funciones permiten recuperarlos sin que el header dependa
 * directamente de esas librerías.
 *
 * Nota:
 *  - Si no se está usando una librería concreta, la función devolverá NULL.
 *  - Los tipos reales se castearían desde void* por el usuario que conozca
 *    la implementación (o por el propio .c en helpers específicos).
 */

void *grx_get_internal_gr_context (GRX_Context *ctx); /* ej. GR_Context*  */
void *grx_get_internal_ren_instance(GRX_Context *ctx); /* ej. Ren_Instance* */
void *grx_get_internal_host_handle(GRX_Context *ctx);  /* ej. Host_Window*  */

/* Setters explícitos para integraciones tipo glue (ej. VS2D) sin depender
 * del layout privado de GRX_Context. Se limitan a guardar los punteros; el
 * ownership sigue siendo del integrador que los creó.
 */
GRX_Result grx_set_internal_gr_context (GRX_Context *ctx, void *gr_ctx);
GRX_Result grx_set_internal_ren_instance(GRX_Context *ctx, void *ren_inst);
GRX_Result grx_set_internal_host_handle(GRX_Context *ctx, void *host_handle);
GRX_Result grx_set_internal_handles(GRX_Context *ctx,
                                    void *gr_ctx,
                                    void *ren_inst,
                                    void *host_handle);

/* -------------------------------------------------------------------------- */

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* GRAPHIC_RECEIVAL_H */
