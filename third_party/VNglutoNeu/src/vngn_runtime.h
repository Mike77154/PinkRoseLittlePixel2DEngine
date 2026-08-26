#ifndef VNGN_RUNTIME_H
#define VNGN_RUNTIME_H

#include "vngn_ir.h"

typedef struct VngnRuntimeApi {
    void *user;
    int (*on_text)(void *user, const char *speaker, const char *text);
    int (*on_narration)(void *user, const char *text);
    int (*on_scene)(void *user, const char *text);
    int (*on_visual)(void *user, const char *op, const char *text);
    int (*on_audio)(void *user, const char *op, const char *text);
    int (*on_log)(void *user, const char *op, const char *text);
} VngnRuntimeApi;

void vngn_runtime_api_init(VngnRuntimeApi *api);

#endif
