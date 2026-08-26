#include "atln/atln_render.h"

void atln_render_state_init(ATLN_RenderState *state)
{
    if (state == 0) return;
    atln_mat4_identity(&state->matrix);
    atln_colormat4_identity(&state->color);
    state->mesh = atln_value_none();
    state->shader = atln_value_none();
    state->texture = atln_value_none();
    state->perspective = 0;
    state->has_mesh = ATLN_FALSE;
    state->has_shader = ATLN_FALSE;
    state->has_texture = ATLN_FALSE;
    state->depth_sort = ATLN_FALSE;
}

void atln_render_state_set_matrix(ATLN_RenderState *state, const ATLN_Mat4 *m)
{
    if (state == 0 || m == 0) return;
    atln_mat4_copy(&state->matrix, m);
}

void atln_render_state_set_color(ATLN_RenderState *state, const ATLN_ColorMat4 *m)
{
    int i;
    if (state == 0 || m == 0) return;
    i = 0;
    while (i < ATLN_MATRIX4_SIZE) {
        state->color.m[i] = m->m[i];
        i = i + 1;
    }
}

void atln_render_state_set_mesh(ATLN_RenderState *state, ATLN_Value mesh)
{
    if (state == 0) return;
    state->mesh = mesh;
    state->has_mesh = ATLN_TRUE;
}

void atln_render_state_set_shader(ATLN_RenderState *state, ATLN_Value shader)
{
    if (state == 0) return;
    state->shader = shader;
    state->has_shader = ATLN_TRUE;
}

void atln_render_state_set_texture(ATLN_RenderState *state, ATLN_Value texture)
{
    if (state == 0) return;
    state->texture = texture;
    state->has_texture = ATLN_TRUE;
}

void atln_render_state_set_perspective(ATLN_RenderState *state, ATLN_Fixed perspective)
{
    if (state == 0) return;
    state->perspective = perspective;
}

void atln_render_state_set_depth_sort(ATLN_RenderState *state, ATLN_Bool enabled)
{
    if (state == 0) return;
    state->depth_sort = enabled;
}

ATLN_Result atln_render_submit_child(const ATLN_RenderCallbacks *cb, ATLN_Value child, const ATLN_RenderState *state)
{
    if (cb == 0 || cb->draw_child == 0 || state == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    return cb->draw_child(cb->user, child, state);
}

ATLN_Result atln_render_submit_model(const ATLN_RenderCallbacks *cb, ATLN_Value model, const ATLN_RenderState *state)
{
    if (cb == 0 || cb->draw_model == 0 || state == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    return cb->draw_model(cb->user, model, state);
}
