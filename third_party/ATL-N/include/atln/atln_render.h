#ifndef ATLN_RENDER_H
#define ATLN_RENDER_H

#include "atln_matrix.h"
#include "atln_value.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_RenderState {
    ATLN_Mat4 matrix;
    ATLN_ColorMat4 color;
    ATLN_Value mesh;
    ATLN_Value shader;
    ATLN_Value texture;
    ATLN_Fixed perspective;
    ATLN_Bool has_mesh;
    ATLN_Bool has_shader;
    ATLN_Bool has_texture;
    ATLN_Bool depth_sort;
} ATLN_RenderState;

typedef struct ATLN_RenderCallbacks {
    void *user;
    ATLN_Result (*begin_fixed)(void *user, int child_count);
    ATLN_Result (*end_fixed)(void *user);
    ATLN_Result (*draw_child)(void *user, ATLN_Value child, const ATLN_RenderState *state);
    ATLN_Result (*draw_model)(void *user, ATLN_Value model, const ATLN_RenderState *state);
} ATLN_RenderCallbacks;

void atln_render_state_init(ATLN_RenderState *state);
void atln_render_state_set_matrix(ATLN_RenderState *state, const ATLN_Mat4 *m);
void atln_render_state_set_color(ATLN_RenderState *state, const ATLN_ColorMat4 *m);
void atln_render_state_set_mesh(ATLN_RenderState *state, ATLN_Value mesh);
void atln_render_state_set_shader(ATLN_RenderState *state, ATLN_Value shader);
void atln_render_state_set_texture(ATLN_RenderState *state, ATLN_Value texture);
void atln_render_state_set_perspective(ATLN_RenderState *state, ATLN_Fixed perspective);
void atln_render_state_set_depth_sort(ATLN_RenderState *state, ATLN_Bool enabled);
ATLN_Result atln_render_submit_child(const ATLN_RenderCallbacks *cb, ATLN_Value child, const ATLN_RenderState *state);
ATLN_Result atln_render_submit_model(const ATLN_RenderCallbacks *cb, ATLN_Value model, const ATLN_RenderState *state);

#ifdef __cplusplus
}
#endif

#endif
