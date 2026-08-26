/* rendimental_core.c - Core agnóstico de Rendimental
 *
 * - Selección por backend registry
 * - Resize robusto (core detecta cambios y llama gfx->resize)
 * - Error detallado con ren_create_ex
 *
 * C89 compatible.
 */

#include "rendimental_internal.h"

/* ------------------------------------------------------------------------- */

static void ren__wire_softfb_view(Ren_Instance *inst)
{
    void *attach_p;
    void *view_p;
    Ren_SoftFB_Attach *attach;

    if (!inst || !inst->win || !inst->gfx) return;
    if (!inst->win->vt || !inst->win->vt->query_interface) return;
    if (!inst->gfx->vt || !inst->gfx->vt->query_interface) return;

    attach_p = inst->win->vt->query_interface(inst->win, REN_IID_SOFTFB_ATTACH);
    view_p = inst->gfx->vt->query_interface(inst->gfx, REN_IID_SOFTFB_VIEW);
    if (!attach_p || !view_p) return;

    attach = (Ren_SoftFB_Attach*)attach_p;
    if (attach->attach) {
        attach->attach(attach->user, (const Ren_SoftFB_View*)view_p);
    }
}

Ren_Result ren_create_ex(const Ren_InitParams *params, Ren_Instance **out_inst)
{
    Ren_Instance *inst;
    Ren_InitParams p;
    const Ren_WindowVTable *wvt;
    const Ren_GfxVTable *gvt;
    int cw = 0, ch = 0;

    if (out_inst) *out_inst = 0;
    if (!params || !out_inst) {
        ren__set_last_error(REN_ERROR_INVALID_ARGUMENT);
        return REN_ERROR_INVALID_ARGUMENT;
    }

    p = *params;

    if (p.win_desc.width <= 0)  p.win_desc.width = 640;
    if (p.win_desc.height <= 0) p.win_desc.height = 480;

    wvt = ren_get_registered_window_backend(p.win_backend);
    if (!wvt || !wvt->create) {
        ren__set_last_error(REN_ERROR_BACKEND_NOT_REGISTERED);
        return REN_ERROR_BACKEND_NOT_REGISTERED;
    }

    gvt = ren_get_registered_gfx_backend(p.gfx_backend);
    if (!gvt || !gvt->create) {
        ren__set_last_error(REN_ERROR_BACKEND_NOT_REGISTERED);
        return REN_ERROR_BACKEND_NOT_REGISTERED;
    }

    inst = (Ren_Instance*)ren__malloc(sizeof(Ren_Instance));
    if (!inst) {
        ren__set_last_error(REN_ERROR_OUT_OF_MEMORY);
        return REN_ERROR_OUT_OF_MEMORY;
    }

    inst->win_vt = wvt;
    inst->gfx_vt = gvt;
    inst->win = 0;
    inst->gfx = 0;
    inst->init_params = p;
    inst->last_w = 0;
    inst->last_h = 0;

    /* Crear ventana */
    inst->win = inst->win_vt->create(&p.win_desc);
    if (!inst->win) {
        ren__free(inst);
        ren__set_last_error(REN_ERROR_BACKEND_FAILED);
        return REN_ERROR_BACKEND_FAILED;
    }
    /* Enlazar vt para que gfx backends puedan consultar interfaces */
    inst->win->vt = inst->win_vt;

    /* Crear gfx */
    inst->gfx = inst->gfx_vt->create(inst->win, &p.gfx_desc);
    if (!inst->gfx) {
        if (inst->win_vt->destroy) inst->win_vt->destroy(inst->win);
        ren__free(inst);
        ren__set_last_error(REN_ERROR_BACKEND_FAILED);
        return REN_ERROR_BACKEND_FAILED;
    }
    inst->gfx->vt = inst->gfx_vt;

    ren__wire_softfb_view(inst);

    /* tamaño inicial */
    if (inst->win_vt->get_client_size) {
        inst->win_vt->get_client_size(inst->win, &cw, &ch);
    }
    inst->last_w = cw;
    inst->last_h = ch;

    if (cw > 0 && ch > 0 && inst->gfx_vt->resize) {
        inst->gfx_vt->resize(inst->gfx, cw, ch);
    }

    *out_inst = inst;
    ren__set_last_error(REN_OK);
    return REN_OK;
}

Ren_Instance *ren_create(const Ren_InitParams *params)
{
    Ren_Instance *inst = 0;
    if (ren_create_ex(params, &inst) != REN_OK) {
        return 0;
    }
    return inst;
}

void ren_destroy(Ren_Instance *inst)
{
    if (!inst) return;

    if (inst->gfx && inst->gfx_vt && inst->gfx_vt->destroy) {
        inst->gfx_vt->destroy(inst->gfx);
    }

    if (inst->win && inst->win_vt && inst->win_vt->destroy) {
        inst->win_vt->destroy(inst->win);
    }

    ren__free(inst);
}

Ren_Window *ren_get_window(Ren_Instance *inst)
{
    return inst ? inst->win : 0;
}

Ren_GfxDevice *ren_get_gfx(Ren_Instance *inst)
{
    return inst ? inst->gfx : 0;
}

void ren_get_client_size(Ren_Instance *inst, int *out_w, int *out_h)
{
    int w = 0, h = 0;
    if (!inst || !out_w || !out_h) return;

    if (inst->win && inst->win_vt && inst->win_vt->get_client_size) {
        inst->win_vt->get_client_size(inst->win, &w, &h);
    }

    *out_w = w;
    *out_h = h;
}

void *ren_get_native_window_handle(Ren_Instance *inst)
{
    if (!inst || !inst->win || !inst->win_vt || !inst->win_vt->get_native_handle) return 0;
    return inst->win_vt->get_native_handle(inst->win);
}

/* ------------------------------------------------------------------------- */
/* Frame                                                                     */
/* ------------------------------------------------------------------------- */

static void ren__maybe_resize(Ren_Instance *inst)
{
    int w = 0, h = 0;

    if (!inst || !inst->win_vt || !inst->gfx_vt) return;
    if (!inst->win_vt->get_client_size) return;

    inst->win_vt->get_client_size(inst->win, &w, &h);
    if (w <= 0 || h <= 0) return;

    if (w != inst->last_w || h != inst->last_h) {
        inst->last_w = w;
        inst->last_h = h;
        if (inst->gfx_vt->resize) {
            inst->gfx_vt->resize(inst->gfx, w, h);
        }
    }
}

void ren_begin_frame(Ren_Instance *inst)
{
    if (!inst || !inst->gfx || !inst->gfx_vt) return;

    ren__maybe_resize(inst);

    if (inst->gfx_vt->begin_frame) {
        inst->gfx_vt->begin_frame(inst->gfx);
    }
}

void ren_clear(Ren_Instance *inst, unsigned long argb)
{
    if (!inst || !inst->gfx || !inst->gfx_vt) return;
    if (inst->gfx_vt->clear) {
        inst->gfx_vt->clear(inst->gfx, argb);
    }
}

void ren_end_frame(Ren_Instance *inst)
{
    if (!inst || !inst->gfx || !inst->gfx_vt) return;

    if (inst->gfx_vt->end_frame) {
        inst->gfx_vt->end_frame(inst->gfx);
    }

    /* Algunos sistemas hacen present a nivel ventana */
    if (inst->win && inst->win_vt && inst->win_vt->present) {
        inst->win_vt->present(inst->win);
    }
}

void ren_draw_rect(Ren_Instance *inst,
                   int x, int y, int w, int h,
                   unsigned long argb)
{
    if (!inst || !inst->gfx || !inst->gfx_vt) return;
    if (inst->gfx_vt->draw_rect) {
        inst->gfx_vt->draw_rect(inst->gfx, x, y, w, h, argb);
    }
}

/* ------------------------------------------------------------------------- */
/* SOFT_FB helper                                                            */
/* ------------------------------------------------------------------------- */

Ren_Result ren_softfb_get_view(Ren_Instance *inst, Ren_SoftFB_View *out_view)
{
    void *p;
    if (!out_view) return REN_ERROR_INVALID_ARGUMENT;
    out_view->pixels_bgra = 0;
    out_view->width = out_view->height = out_view->stride_bytes = 0;

    if (!inst || !inst->gfx || !inst->gfx_vt) return REN_ERROR_INVALID_ARGUMENT;

    if (!inst->gfx->vt || !inst->gfx->vt->query_interface) {
        return REN_ERROR_NOT_SUPPORTED;
    }

    p = inst->gfx->vt->query_interface(inst->gfx, REN_IID_SOFTFB_VIEW);
    if (!p) return REN_ERROR_NOT_SUPPORTED;

    *out_view = *(const Ren_SoftFB_View*)p;
    return REN_OK;
}

