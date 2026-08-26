#ifndef REND_PROFILED_WINDOW_H
#define REND_PROFILED_WINDOW_H

#include "../../rendimental_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Ren_ProfiledWindowConfig {
    const char *profile_name;
    int default_width;
    int default_height;
    void *native;
} Ren_ProfiledWindowConfig;

Ren_Window *ren_profiled_window_create(const Ren_ProfiledWindowConfig *cfg,
                                       const Ren_WindowDesc *desc);
void ren_profiled_window_destroy(Ren_Window *win);
void ren_profiled_window_get_client_size(Ren_Window *win, int *out_w, int *out_h);
void *ren_profiled_window_get_native_handle(Ren_Window *win);
void ren_profiled_window_present(Ren_Window *win);
void *ren_profiled_window_query_interface(Ren_Window *win, const char *iid);

#ifdef __cplusplus
}
#endif

#endif /* REND_PROFILED_WINDOW_H */
