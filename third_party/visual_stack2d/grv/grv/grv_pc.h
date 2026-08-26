/* grv_pc.h
 *
 * Integración de Graphic Receival (GRX) con Rendimental + Hostaile en PC.
 *
 * Este módulo ofrece helpers para:
 *  - Adjuntar un Ren_Instance existente a un GRX_Context usando un GRX_Surface.
 *  - Ejecutar un main loop simple basado en hostaile (host_poll_events).
 *
 * No crea ventanas ni Ren_Instance; asume que:
 *  - Tú creas el Ren_Instance (ren_create / ren_init).
 *  - Tú creas el GRX_Context (grx_create).
 *  - Tú configuras gr-apix / backends si lo necesitas.
 */

#ifndef GRV_PC_H
#define GRV_PC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "graphic_receival.h"
#include "rendimental.h"
#include "hostaile.h"

/* -------------------------------------------------------------------------
 *  Adjuntar Rendimental a GRX en PC
 * ------------------------------------------------------------------------- */

/*
 * grv_pc_attach_rendimental
 *
 * Conecta un Ren_Instance existente a un GRX_Context usando un GRX_Surface
 * interno que:
 *   - Usa ren_get_client_size para get_size.
 *   - Usa ren_begin_frame / ren_end_frame para begin/end_frame.
 *   - No hace nada en present/make_current (Rendimental se encarga).
 *
 * Requisitos:
 *   - ctx  != NULL (creado por grx_create).
 *   - inst != NULL (creado por ren_create / ren_init).
 */
GRX_Result grv_pc_attach_rendimental(GRX_Context *ctx,
                                     Ren_Instance *inst);

/* -------------------------------------------------------------------------
 *  Main loop simple usando Hostaile
 * ------------------------------------------------------------------------- */

/*
 * grv_pc_main_loop
 *
 * Ejecuta un loop de aplicación básico:
 *
 *   while (!quit) {
 *       if (host_poll_events()) break;
 *       grx_run_frame(ctx, frame_cb, user_data);
 *   }
 *
 * Parámetros:
 *   - ctx:       contexto GRX válido.
 *   - frame_cb:  callback de frame del "world" (puede ser NULL).
 *   - user_data: puntero de usuario que pasa directo a frame_cb.
 *
 * Retorno:
 *   - 0 en salida normal.
 *   - <0 si ctx es NULL u otro error básico.
 */
int grv_pc_main_loop(GRX_Context *ctx,
                     GRX_FrameCallback frame_cb,
                     void *user_data);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* GRV_PC_H */
