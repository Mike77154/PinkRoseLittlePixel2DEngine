/* grv_pc.c - Integración Graphic Receival + Rendimental + Hostaile (PC)
 *
 * Este módulo asume un entorno de PC (Win/Linux/Mac) donde:
 *   - Rendimental se encarga de la ventana + dispositivo gráfico (Ren_Instance).
 *   - Hostaile se encarga de tiempo + eventos (host_poll_events / host_time_seconds).
 *   - Graphic Receival (GRX) actúa como "replicador de pintura" de alto nivel.
 *
 * Objetivo:
 *   - Proveer funciones para:
 *       1) Conectar un Ren_Instance existente a un GRX_Context vía un GRX_Surface.
 *       2) Ejecutar un main loop básico usando hostaile para eventos.
 *
 * Notas:
 *   - Este archivo no crea la ventana ni el Ren_Instance; asume que ya existen.
 *   - El GRX_Context también debe existir (creado con grx_create).
 *   - El world/frame callback de GRX podrá emitir comandos gráficos usando
 *     las capas que el usuario haya conectado (gr-apix, etc.).
 */

#include "graphic_receival.h"
#include "rendimental/rendimental.h"
#include "hostaile/hostaile.h"

/* -------------------------------------------------------------------------
 * Surface basado en Ren_Instance (PC)
 *
 * Usamos Ren_Instance como "user" del GRX_Surface y adaptamos las llamadas
 * de GRX_SurfaceVTable a las funciones de Rendimental:
 *
 *   - get_size     -> ren_get_client_size
 *   - begin_frame  -> ren_begin_frame
 *   - end_frame    -> ren_end_frame
 *   - present      -> no-op (ren_end_frame ya presenta internamente)
 *   - make_current -> no-op (se asume que Rendimental se encarga)
 * ------------------------------------------------------------------------- */

static void grv_pc_surface_get_size(GRX_Surface *s,
                                    int *out_w,
                                    int *out_h)
{
    Ren_Instance *inst;

    if (!s || !out_w || !out_h) {
        return;
    }

    inst = (Ren_Instance*)s->user;
    if (!inst) {
        *out_w = 0;
        *out_h = 0;
        return;
    }

    ren_get_client_size(inst, out_w, out_h);
}

static void grv_pc_surface_begin_frame(GRX_Surface *s)
{
    Ren_Instance *inst;

    if (!s) {
        return;
    }

    inst = (Ren_Instance*)s->user;
    if (!inst) {
        return;
    }

    ren_begin_frame(inst);
}

static void grv_pc_surface_end_frame(GRX_Surface *s)
{
    Ren_Instance *inst;

    if (!s) {
        return;
    }

    inst = (Ren_Instance*)s->user;
    if (!inst) {
        return;
    }

    /* ren_end_frame ya realiza el present en la mayoría de backends
     * (swap/present). Graphic Receival llamará también a surface->present,
     * pero aquí lo dejamos como no-op para evitar presentar dos veces. */
    ren_end_frame(inst);
}

/* No-op: Rendimental decide cómo hacer el present interno. */
static void grv_pc_surface_present(GRX_Surface *s)
{
    (void)s;
}

/* No-op: el backend de ventana/gráficos de Rendimental se encarga de
 * activar contexto (GL/DX/etc.) cuando corresponde. */
static void grv_pc_surface_make_current(GRX_Surface *s)
{
    (void)s;
}

/* VTable estática para surfaces basados en Ren_Instance. */
static const GRX_SurfaceVTable grv_pc_surface_vt = {
    grv_pc_surface_get_size,
    grv_pc_surface_begin_frame,
    grv_pc_surface_end_frame,
    grv_pc_surface_present,
    grv_pc_surface_make_current
};

/* -------------------------------------------------------------------------
 *  API: adjuntar Ren_Instance a un GRX_Context (PC)
 * ------------------------------------------------------------------------- */

/*
 * grv_pc_attach_rendimental
 *
 * Conecta un Ren_Instance existente a un GRX_Context usando un GRX_Surface
 * que envuelve al Ren_Instance.
 *
 * Requisitos:
 *   - ctx  != NULL y creado con grx_create.
 *   - inst != NULL, previamente creado (ren_create en tu código).
 *
 * Efectos:
 *   - Crea un GRX_Surface cuyo "user" es inst y cuya vtable llama a
 *     ren_begin_frame / ren_end_frame / ren_get_client_size.
 *   - Llama internamente a grx_set_surface(ctx, &surface).
 *
 * Tras esto, grx_run_frame(ctx, ...) usará Rendimental para el ciclo
 * begin/end de frame y tamaño de cliente, mientras que la lógica de
 * "pintura" sigue siendo responsabilidad de tu world/engine.
 */
GRX_Result grv_pc_attach_rendimental(GRX_Context *ctx,
                                     Ren_Instance *inst)
{
    GRX_Surface surface;

    if (!ctx || !inst) {
        return GRX_ERR_INVALID_ARG;
    }

    surface.user = (void*)inst;
    surface.vt   = &grv_pc_surface_vt;

    return grx_set_surface(ctx, &surface);
}

/* -------------------------------------------------------------------------
 *  API: main loop simple usando Hostaile
 * ------------------------------------------------------------------------- */

/*
 * grv_pc_main_loop
 *
 * Ejecuta un loop de aplicación simple:
 *
 *   while (!quit) {
 *       if (host_poll_events()) break;
 *       grx_run_frame(ctx, frame_cb, user_data);
 *   }
 *
 * Uso:
 *   - Ideal para prototipos en PC donde Hostaile ya tiene un backend
 *     implementado (ej. hostaile_win32_gl / hostaile_win32_dx).
 *   - El frame_cb recibirá el GRX_Context y un user_data para emitir
 *     comandos gráficos (vía gr-apix, etc.).
 *
 * Notas:
 *   - No hace control fino de FPS; sólo delega la sincronización en
 *     el backend de gráficos (vsync) y en el propio sistema.
 *   - Si deseas control estricto de time-step, puedes ampliar esta
 *     función usando host_time_seconds() para medir delta_t por frame.
 */
int grv_pc_main_loop(GRX_Context *ctx,
                     GRX_FrameCallback frame_cb,
                     void *user_data)
{
    int quit;

    if (!ctx) {
        return -1;
    }

    quit = 0;
    while (!quit) {
        /* Procesar eventos del sistema/ventana. Si host_poll_events
         * devuelve distinto de 0, interpretamos que se debe salir. */
        if (host_poll_events()) {
            quit = 1;
            break;
        }

        /* Ejecutar un frame de Graphic Receival + Rendimental +
         * cualquier backend conectado (gr-apix, etc.). */
        grx_run_frame(ctx, frame_cb, user_data);
    }

    return 0;
}

/* ------------------------------------------------------------------------- */
/* Fin de grv_pc.c */
/* ------------------------------------------------------------------------- */
