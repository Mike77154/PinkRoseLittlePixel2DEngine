/* rendimental_internal.h - Solo para implementación de core/backends */

#ifndef RENDIMENTAL_INTERNAL_H
#define RENDIMENTAL_INTERNAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h> /* size_t */

#include "rendimental_backend.h"

/* ------------------------------------------------------------------------- */
/* Allocator interno                                                        */
/* ------------------------------------------------------------------------- */

typedef struct Ren_Allocator {
    void *(*malloc_fn)(void *user, size_t size);
    void  (*free_fn)  (void *user, void *ptr);
    void *user;
} Ren_Allocator;

void ren__allocator_set(const Ren_Allocator *a);
void ren__allocator_get(Ren_Allocator *out_a);

void *ren__malloc(size_t size);
void  ren__free(void *ptr);

/* ------------------------------------------------------------------------- */
/* Estado global de error                                                   */
/* ------------------------------------------------------------------------- */

void       ren__set_last_error(Ren_Result r);
Ren_Result ren__get_last_error(void);

/* ------------------------------------------------------------------------- */
/* Estructura interna de la instancia                                       */
/* ------------------------------------------------------------------------- */

struct Ren_Instance {
    const Ren_WindowVTable *win_vt;
    const Ren_GfxVTable    *gfx_vt;

    Ren_Window    *win;
    Ren_GfxDevice *gfx;

    Ren_InitParams init_params; /* copia por depuración */

    int last_w;
    int last_h;
};

#ifdef __cplusplus
}
#endif

#endif /* RENDIMENTAL_INTERNAL_H */
