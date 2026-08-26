/* graphic_receival.c
 *
 * Implementación base de Graphic Receival (GRX).
 *
 * Objetivos de esta versión:
 *  - C89 puro, sin stdlib, sin asignación dinámica explícita.
 *  - Pensado para poder compilar tanto en PC como en targets tipo NES/SNES.
 *  - Actuar como:
 *      - Replicador de "pintura" en un surface (ventana / framebuffer).
 *      - Filtro alineador de backends según OS / hardware / consola / PC.
 *
 * Notas:
 *  - La integración con gr-apix / rendimental / hostaile se hace vía
 *    los punteros internos (void*) del contexto y funciones
 *    grx_get_internal_*.
 *  - Esta implementación usa un pool estático de contextos (GRX_MAX_CONTEXTS)
 *    para evitar malloc/free.
 */

#include "graphic_receival.h"

/* --------------------------------------------------------------------------
 *  Configuración del pool interno (sin malloc)
 * -------------------------------------------------------------------------- */

#ifndef GRX_MAX_CONTEXTS
#define GRX_MAX_CONTEXTS 4
#endif

/* --------------------------------------------------------------------------
 *  Definición interna de GRX_Context
 * -------------------------------------------------------------------------- */

struct GRX_Context {
    int          in_use;
    GRX_Config   cfg;
    GRX_Surface  surface;
    GRX_DeviceCaps caps;

    /* Punteros internos para backends reales (gr-apix, rendimental, hostaile).
     * Se inicializan a 0 aquí. La integración real se hará en el futuro. */
    void        *gr_ctx;       /* ej. GR_Context* (gr-apix) */
    void        *ren_inst;     /* ej. Ren_Instance* (rendimental) */
    void        *host_handle;  /* ej. Host_Window* (hostaile) */
};

/* --------------------------------------------------------------------------
 *  Pool estático de contextos
 * -------------------------------------------------------------------------- */

static GRX_Context grx_context_pool[GRX_MAX_CONTEXTS];

/* --------------------------------------------------------------------------
 *  Helpers internos (estáticos)
 * -------------------------------------------------------------------------- */

static void grx_zero_caps(GRX_DeviceCaps *caps)
{
    GRX_Limits *lim;

    if (!caps) {
        return;
    }

    caps->logical_width  = 0;
    caps->logical_height = 0;
    caps->logical_color_format = GRX_COLOR_UNKNOWN;

    lim = &caps->limits;
    lim->max_sprites        = -1;
    lim->max_texture_size   = -1;
    lim->max_render_targets = -1;
    lim->vram_kb            = -1;
    lim->max_palette_entries = -1;
    lim->target_fps_min     = 0.0f;
    lim->target_fps_max     = 0.0f;

    caps->features_mask = 0u;

    caps->reserved[0] = 0u;
    caps->reserved[1] = 0u;
    caps->reserved[2] = 0u;
    caps->reserved[3] = 0u;
}

/* Aplica los límites forzados del usuario sobre los límites del backend:
 * - Si use_forced_limits == 0, no hace nada.
 * - Si no, recorta (mínimo) los valores positivos que tengan sentido. */
static void grx_apply_forced_limits(const GRX_Config *cfg,
                                    GRX_DeviceCaps *caps)
{
    GRX_Limits *lim;
    const GRX_Limits *f;

    if (!cfg || !caps) {
        return;
    }

    if (!cfg->use_forced_limits) {
        return;
    }

    lim = &caps->limits;
    f   = &cfg->forced_limits;

    /* max_sprites */
    if (f->max_sprites > 0) {
        if (lim->max_sprites < 0 || lim->max_sprites > f->max_sprites) {
            lim->max_sprites = f->max_sprites;
        }
    }

    /* max_texture_size */
    if (f->max_texture_size > 0) {
        if (lim->max_texture_size < 0 || lim->max_texture_size > f->max_texture_size) {
            lim->max_texture_size = f->max_texture_size;
        }
    }

    /* max_render_targets */
    if (f->max_render_targets > 0) {
        if (lim->max_render_targets < 0 || lim->max_render_targets > f->max_render_targets) {
            lim->max_render_targets = f->max_render_targets;
        }
    }

    /* vram_kb */
    if (f->vram_kb > 0) {
        if (lim->vram_kb < 0 || lim->vram_kb > f->vram_kb) {
            lim->vram_kb = f->vram_kb;
        }
    }

    /* max_palette_entries */
    if (f->max_palette_entries > 0) {
        if (lim->max_palette_entries < 0 || lim->max_palette_entries > f->max_palette_entries) {
            lim->max_palette_entries = f->max_palette_entries;
        }
    }

    /* target_fps_min/max:
     * aquí tomamos el solapamiento del rango. Para simplificar,
     * si el backend no tiene rango (0), usamos el forzado. */
    if (f->target_fps_min > 0.0f) {
        if (lim->target_fps_min <= 0.0f || lim->target_fps_min < f->target_fps_min) {
            lim->target_fps_min = f->target_fps_min;
        }
    }

    if (f->target_fps_max > 0.0f) {
        if (lim->target_fps_max <= 0.0f || lim->target_fps_max > f->target_fps_max) {
            lim->target_fps_max = f->target_fps_max;
        }
    }
}

/* Rellena las capacidades del dispositivo/pipeline según la configuración:
 *  - Usa render_mode + pc_gfx + console_type + logical_* para
 *    construir una descripción coherente tanto para PC como NES/SNES/Xbox360.
 *
 * Esta es la parte "alineador de backend" a nivel de capacidades.
 */
static void grx_build_caps_from_config(const GRX_Config *cfg,
                                       GRX_DeviceCaps *caps)
{
    GRX_Limits *lim;

    if (!cfg || !caps) {
        return;
    }

    grx_zero_caps(caps);

    caps->logical_width  = cfg->logical_width;
    caps->logical_height = cfg->logical_height;
    caps->logical_color_format = cfg->logical_color_format;

    lim = &caps->limits;

    /* Valores genéricos por defecto */
    lim->max_sprites        = -1;
    lim->max_texture_size   = -1;
    lim->max_render_targets = 1;
    lim->vram_kb            = -1;
    lim->max_palette_entries = -1;
    lim->target_fps_min     = cfg->target_fps;
    lim->target_fps_max     = cfg->target_fps;

    caps->features_mask = 0u;

    /* Clasificación por modo: PC vs Consola */
    if (cfg->render_mode == GRX_RENDER_MODE_PC) {
        /* PC / Desktop pipeline */
        if (cfg->pc_gfx == GRX_PC_GFX_OPENGL ||
            cfg->pc_gfx == GRX_PC_GFX_DIRECTX9 ||
            cfg->pc_gfx == GRX_PC_GFX_DIRECTX11 ||
            cfg->pc_gfx == GRX_PC_GFX_VULKAN) {

            /* GPUs 3D "modernas": soportan casi todo */
            caps->features_mask |= GRX_FEATURE_DEPTH_BUFFER;
            caps->features_mask |= GRX_FEATURE_STENCIL_BUFFER;
            caps->features_mask |= GRX_FEATURE_SHADERS;
            caps->features_mask |= GRX_FEATURE_MULTIPLE_RTS;
            caps->features_mask |= GRX_FEATURE_TEXTURE_FILTERING;

            lim->max_texture_size   = 4096;
            lim->max_render_targets = 4;
            lim->vram_kb            = 256 * 1024; /* 256MB como baseline */
            lim->max_palette_entries = 0;
        }
        else if (cfg->pc_gfx == GRX_PC_GFX_GDI ||
                 cfg->pc_gfx == GRX_PC_GFX_NONE) {

            /* GDI / software: sin 3D, sólo blits */
            caps->features_mask |= GRX_FEATURE_TEXTURE_FILTERING;

            lim->max_texture_size   = 2048;
            lim->max_render_targets = 1;
            lim->vram_kb            = -1;
            lim->max_palette_entries = 0;
        }
    }
    else {
        /* Consolas / pipelines no PC */
        switch (cfg->console_type) {
        case GRX_CONSOLE_NES:
            caps->features_mask |= GRX_FEATURE_TILED_BACKGROUND;
            caps->features_mask |= GRX_FEATURE_SPRITES;
            caps->features_mask |= GRX_FEATURE_PALETTE_BANKS;

            lim->max_sprites        = 64;
            lim->max_texture_size   = 256; /* tiles / patrones */
            lim->max_render_targets = 1;
            lim->vram_kb            = 2 * 1024;
            lim->max_palette_entries = 64;
            lim->target_fps_min     = 60.0f;
            lim->target_fps_max     = 60.0f;
            break;

        case GRX_CONSOLE_SNES:
            caps->features_mask |= GRX_FEATURE_TILED_BACKGROUND;
            caps->features_mask |= GRX_FEATURE_SPRITES;
            caps->features_mask |= GRX_FEATURE_PALETTE_BANKS;

            lim->max_sprites        = 128;
            lim->max_texture_size   = 512;
            lim->max_render_targets = 1;
            lim->vram_kb            = 64 * 1024;
            lim->max_palette_entries = 256;
            lim->target_fps_min     = 60.0f;
            lim->target_fps_max     = 60.0f;
            break;

        case GRX_CONSOLE_PSX:
        case GRX_CONSOLE_PS2:
        case GRX_CONSOLE_DREAMCAST:
        case GRX_CONSOLE_XBOX:
        case GRX_CONSOLE_XBOX360:
            /* Consolas 3D programables */
            caps->features_mask |= GRX_FEATURE_DEPTH_BUFFER;
            caps->features_mask |= GRX_FEATURE_STENCIL_BUFFER;
            caps->features_mask |= GRX_FEATURE_SHADERS;
            caps->features_mask |= GRX_FEATURE_MULTIPLE_RTS;
            caps->features_mask |= GRX_FEATURE_TEXTURE_FILTERING;

            lim->max_sprites        = -1;
            lim->max_texture_size   = 1024; /* baseline, ajustable */
            lim->max_render_targets = 4;
            lim->vram_kb            = 256 * 1024; /* 256MB como referencia */
            lim->max_palette_entries = 0;
            lim->target_fps_min     = cfg->target_fps;
            lim->target_fps_max     = cfg->target_fps;
            break;

        case GRX_CONSOLE_N64:
        case GRX_CONSOLE_GAMECUBE:
        case GRX_CONSOLE_WII:
            caps->features_mask |= GRX_FEATURE_DEPTH_BUFFER;
            caps->features_mask |= GRX_FEATURE_TEXTURE_FILTERING;

            lim->max_texture_size   = 1024;
            lim->max_render_targets = 1;
            lim->vram_kb            = 4 * 1024 * 1024;
            lim->max_palette_entries = 0;
            lim->target_fps_min     = cfg->target_fps;
            lim->target_fps_max     = cfg->target_fps;
            break;

        case GRX_CONSOLE_GENERIC_TILE:
            caps->features_mask |= GRX_FEATURE_TILED_BACKGROUND;
            caps->features_mask |= GRX_FEATURE_SPRITES;
            caps->features_mask |= GRX_FEATURE_PALETTE_BANKS;

            lim->max_sprites        = 256;
            lim->max_texture_size   = 512;
            lim->max_render_targets = 1;
            lim->vram_kb            = 64 * 1024;
            lim->max_palette_entries = 256;
            break;

        case GRX_CONSOLE_GENERIC_FRAMEBUFFER:
        case GRX_CONSOLE_NONE:
        default:
            /* Sin info, dejamos los defaults */
            break;
        }
    }

    /* Aplicar máscara de features forzados: si es !=0, recorta. */
    if (cfg->forced_features_mask != 0u) {
        caps->features_mask &= cfg->forced_features_mask;
    }

    /* Aplicar límites forzados (si cfg->use_forced_limits != 0). */
    grx_apply_forced_limits(cfg, caps);
}

/* Busca un slot libre en el pool estático */
static GRX_Context *grx_alloc_context(void)
{
    int i;

    for (i = 0; i < GRX_MAX_CONTEXTS; ++i) {
        if (!grx_context_pool[i].in_use) {
            grx_context_pool[i].in_use = 1;
            return &grx_context_pool[i];
        }
    }

    return (GRX_Context *)0;
}

/* Libera un contexto del pool */
static void grx_free_context(GRX_Context *ctx)
{
    if (!ctx) {
        return;
    }

    ctx->in_use = 0;
}

/* --------------------------------------------------------------------------
 *  API pública
 * -------------------------------------------------------------------------- */

void grx_config_init(GRX_Config *cfg)
{
    GRX_Limits *lim;

    if (!cfg) {
        return;
    }

    /* Valores por defecto "PC, Windows, x64, OpenGL, 640x360, 16:9, 60fps" */

    cfg->render_mode  = GRX_RENDER_MODE_PC;
    cfg->pc_gfx       = GRX_PC_GFX_OPENGL;
    cfg->console_type = GRX_CONSOLE_NONE;

    cfg->os           = GRX_OS_WINDOWS;
    cfg->arch         = GRX_ARCH_X64;
    cfg->bits         = 64;

    cfg->logical_width  = 640;
    cfg->logical_height = 360;

    cfg->aspect_x = 16;
    cfg->aspect_y = 9;

    cfg->logical_color_format = GRX_COLOR_RGBA_8888;

    cfg->target_fps     = 60.0f;
    cfg->vsync_enabled  = 1;

    cfg->forced_features_mask = 0u;

    cfg->use_forced_limits = 0;
    lim = &cfg->forced_limits;
    lim->max_sprites        = -1;
    lim->max_texture_size   = -1;
    lim->max_render_targets = -1;
    lim->vram_kb            = -1;
    lim->max_palette_entries = -1;
    lim->target_fps_min     = 0.0f;
    lim->target_fps_max     = 0.0f;

    cfg->use_gr_apix     = 0;
    cfg->use_rendimental = 0;
    cfg->use_hostaile    = 0;

    cfg->user_data  = (void *)0;
    cfg->user_flags = 0u;
}

GRX_Result grx_create(const GRX_Config *cfg,
                      const GRX_Surface *surface,
                      GRX_Context **out_ctx)
{
    GRX_Context *ctx;

    if (!cfg || !surface || !out_ctx) {
        return GRX_ERR_INVALID_ARG;
    }

    ctx = grx_alloc_context();
    if (!ctx) {
        return GRX_ERR_OUT_OF_MEMORY;
    }

    /* Copiar configuración y surface */
    ctx->cfg     = *cfg;
    ctx->surface = *surface;

    /* Inicializar punteros internos a 0 (sin integrar nada todavía) */
    ctx->gr_ctx      = (void *)0;
    ctx->ren_inst    = (void *)0;
    ctx->host_handle = (void *)0;

    /* Construir capacidades a partir de la configuración */
    grx_build_caps_from_config(&ctx->cfg, &ctx->caps);

    *out_ctx = ctx;
    return GRX_OK;
}

void grx_destroy(GRX_Context *ctx)
{
    if (!ctx) {
        return;
    }

    /* Aquí, en una integración real, se liberarían recursos de:
     *  - gr_ctx (gr-apix)
     *  - ren_inst (rendimental)
     *  - host_handle (hostaile)
     *
     * Por ahora sólo liberamos el contexto del pool.
     */
    grx_free_context(ctx);
}

GRX_Result grx_set_surface(GRX_Context *ctx,
                           const GRX_Surface *surface)
{
    if (!ctx || !surface) {
        return GRX_ERR_INVALID_ARG;
    }

    ctx->surface = *surface;
    return GRX_OK;
}

const GRX_Surface *grx_get_surface(const GRX_Context *ctx)
{
    if (!ctx) {
        return (const GRX_Surface *)0;
    }

    return &ctx->surface;
}

GRX_Result grx_get_device_caps(GRX_Context *ctx,
                               GRX_DeviceCaps *out_caps)
{
    if (!ctx || !out_caps) {
        return GRX_ERR_INVALID_ARG;
    }

    *out_caps = ctx->caps;
    return GRX_OK;
}

GRX_Result grx_get_config(const GRX_Context *ctx,
                          GRX_Config *out_cfg)
{
    if (!ctx || !out_cfg) {
        return GRX_ERR_INVALID_ARG;
    }

    *out_cfg = ctx->cfg;
    return GRX_OK;
}

/* --------------------------------------------------------------------------
 *  Ciclo de frame
 * -------------------------------------------------------------------------- */

GRX_Result grx_begin_frame(GRX_Context *ctx)
{
    const GRX_SurfaceVTable *vt;
    GRX_Surface *s;

    if (!ctx) {
        return GRX_ERR_INVALID_ARG;
    }

    s  = &ctx->surface;
    vt = s->vt;
    if (!vt) {
        return GRX_ERR_NOT_INITIALIZED;
    }

    /* Hacer contexto current si aplica */
    if (vt->make_current) {
        vt->make_current(s);
    }

    /* Avisar inicio de frame físico si aplica */
    if (vt->begin_frame) {
        vt->begin_frame(s);
    }

    /* En una integración real, aquí se haría:
     *  - ren_begin_frame(ren_inst)
     *  - configuración de viewport/ortho en base a cfg.logical_width/height
     *  - etc.
     */

    return GRX_OK;
}

GRX_Result grx_end_frame(GRX_Context *ctx)
{
    const GRX_SurfaceVTable *vt;
    GRX_Surface *s;

    if (!ctx) {
        return GRX_ERR_INVALID_ARG;
    }

    s  = &ctx->surface;
    vt = s->vt;
    if (!vt) {
        return GRX_ERR_NOT_INITIALIZED;
    }

    /* En una integración real, aquí se haría:
     *  - ren_end_frame(ren_inst)    (lo que internamente haría el present de backend)
     *  - o bien gr_present(gr_ctx)  para traducir comandos de gr-apix
     */

    /* Final de frame físico si aplica */
    if (vt->end_frame) {
        vt->end_frame(s);
    }

    /* Presentar contenido en el lienzo (swap/present/blit) */
    if (vt->present) {
        vt->present(s);
    }

    return GRX_OK;
}

GRX_Result grx_run_frame(GRX_Context *ctx,
                         GRX_FrameCallback frame_cb,
                         void *user_data)
{
    GRX_Result r;

    if (!ctx) {
        return GRX_ERR_INVALID_ARG;
    }

    /* 1) Preparar el surface / contexto físico */
    r = grx_begin_frame(ctx);
    if (r != GRX_OK) {
        return r;
    }

    /* 2) Lógica del mundo: aquí se emite la "pintura completa" hacia la
     *    capa gráfica integrada (gr-apix / rendimental / etc.).
     *
     *    En esta versión base, los punteros internos están a 0.
     *    El usuario podría (en el futuro) asignarlos manualmente o
     *    usar helpers del .c para conectarlos.
     */
    if (frame_cb) {
        frame_cb(ctx, user_data);
    }

    /* 3) Finalizar frame y presentar al surface físico */
    r = grx_end_frame(ctx);
    return r;
}

/* --------------------------------------------------------------------------
 *  Getters de punteros internos (hooks de integración)
 * -------------------------------------------------------------------------- */

void *grx_get_internal_gr_context(GRX_Context *ctx)
{
    if (!ctx) {
        return (void *)0;
    }

    return ctx->gr_ctx;
}

void *grx_get_internal_ren_instance(GRX_Context *ctx)
{
    if (!ctx) {
        return (void *)0;
    }

    return ctx->ren_inst;
}

void *grx_get_internal_host_handle(GRX_Context *ctx)
{
    if (!ctx) {
        return (void *)0;
    }

    return ctx->host_handle;
}

GRX_Result grx_set_internal_gr_context(GRX_Context *ctx, void *gr_ctx)
{
    if (!ctx) {
        return GRX_ERR_INVALID_ARG;
    }

    ctx->gr_ctx = gr_ctx;
    return GRX_OK;
}

GRX_Result grx_set_internal_ren_instance(GRX_Context *ctx, void *ren_inst)
{
    if (!ctx) {
        return GRX_ERR_INVALID_ARG;
    }

    ctx->ren_inst = ren_inst;
    return GRX_OK;
}

GRX_Result grx_set_internal_host_handle(GRX_Context *ctx, void *host_handle)
{
    if (!ctx) {
        return GRX_ERR_INVALID_ARG;
    }

    ctx->host_handle = host_handle;
    return GRX_OK;
}

GRX_Result grx_set_internal_handles(GRX_Context *ctx,
                                    void *gr_ctx,
                                    void *ren_inst,
                                    void *host_handle)
{
    if (!ctx) {
        return GRX_ERR_INVALID_ARG;
    }

    ctx->gr_ctx = gr_ctx;
    ctx->ren_inst = ren_inst;
    ctx->host_handle = host_handle;
    return GRX_OK;
}

/* -------------------------------------------------------------------------- */
/* Fin de graphic_receival.c */
/* -------------------------------------------------------------------------- */
