#include "prlp2d_howlund_window89.h"

#include <string.h>

static unsigned int prlp2d_howlund89_flags_from_config(const gwc89_config *cfg)
{
    unsigned int flags;
    flags = 0U;
    if (!cfg) return flags;
    if (cfg->visible) flags |= HOWM89_WINDOW_VISIBLE;
    if (cfg->resizable) flags |= HOWM89_WINDOW_RESIZABLE;
    if (cfg->decorated && cfg->play_mode == GWC89_MODE_WINDOWED) flags |= HOWM89_WINDOW_DECORATED;
    if (cfg->always_on_top) flags |= HOWM89_WINDOW_TOPMOST;
    if (cfg->play_mode == GWC89_MODE_FULLSCREEN ||
        cfg->play_mode == GWC89_MODE_BORDERLESS_FULLSCREEN) {
        flags |= HOWM89_WINDOW_FULLSCREEN;
    }
    return flags;
}

static int prlp2d_howlund89_create_window(void *user, const gwc89_config *cfg)
{
    PRLP2DHowlundWindow89 *state;
    HOWM89_WindowDesc desc;
    int w;
    int h;
    state = (PRLP2DHowlundWindow89 *)user;
    if (!state || !cfg || state->window) return 0;
    howm89_window_desc_defaults(&desc);
    desc.title = cfg->title;
    desc.width = cfg->client_width;
    desc.height = cfg->client_height;
    desc.flags = prlp2d_howlund89_flags_from_config(cfg);
    if (!cfg->position_auto) {
        desc.x = cfg->position_x;
        desc.y = cfg->position_y;
    }
    state->window = howm89_window_create_ex(&desc);
    if (!state->window) return 0;
    state->fullscreen = (cfg->play_mode == GWC89_MODE_FULLSCREEN ||
                         cfg->play_mode == GWC89_MODE_BORDERLESS_FULLSCREEN) ? 1 : 0;
    state->created = 1;
    w = 0;
    h = 0;
    (void)howm89_window_get_size(state->window, &w, &h);
    return 1;
}

static int prlp2d_howlund89_apply_window(void *user, const gwc89_config *cfg)
{
    PRLP2DHowlundWindow89 *state;
    int want_fullscreen;
    int decorated;
    HOWM89_Result r;
    state = (PRLP2DHowlundWindow89 *)user;
    if (!state || !state->window || !cfg) return 0;

    r = howm89_window_set_title(state->window, cfg->title);
    if (r != HOWM89_OK && r != HOWM89_ERROR_NOT_SUPPORTED) return 0;

    want_fullscreen = (cfg->play_mode == GWC89_MODE_FULLSCREEN ||
                       cfg->play_mode == GWC89_MODE_BORDERLESS_FULLSCREEN) ? 1 : 0;
    decorated = (cfg->decorated && cfg->play_mode == GWC89_MODE_WINDOWED) ? 1 : 0;

    /* Exit fullscreen before applying windowed geometry/styles. */
    if (state->fullscreen && !want_fullscreen) {
        r = howm89_window_set_fullscreen(state->window, HOWM89_FALSE);
        if (r != HOWM89_OK && r != HOWM89_ERROR_NOT_SUPPORTED) return 0;
        if (r == HOWM89_OK) state->fullscreen = 0;
    }

    r = howm89_window_set_resizable(state->window, cfg->resizable ? HOWM89_TRUE : HOWM89_FALSE);
    if (r != HOWM89_OK && r != HOWM89_ERROR_NOT_SUPPORTED) return 0;
    r = howm89_window_set_decorated(state->window, decorated ? HOWM89_TRUE : HOWM89_FALSE);
    if (r != HOWM89_OK && r != HOWM89_ERROR_NOT_SUPPORTED) return 0;
    r = howm89_window_set_topmost(state->window, cfg->always_on_top ? HOWM89_TRUE : HOWM89_FALSE);
    if (r != HOWM89_OK && r != HOWM89_ERROR_NOT_SUPPORTED) return 0;

    if (!want_fullscreen) {
        r = howm89_window_set_size(state->window, cfg->client_width, cfg->client_height);
        if (r != HOWM89_OK && r != HOWM89_ERROR_NOT_SUPPORTED) return 0;
        if (!cfg->position_auto) {
            r = howm89_window_set_position(state->window, cfg->position_x, cfg->position_y);
            if (r != HOWM89_OK && r != HOWM89_ERROR_NOT_SUPPORTED) return 0;
        }
    } else if (!state->fullscreen) {
        /* Enter fullscreen only after the ordinary window style is established. */
        r = howm89_window_set_fullscreen(state->window, HOWM89_TRUE);
        if (r != HOWM89_OK && r != HOWM89_ERROR_NOT_SUPPORTED) return 0;
        if (r == HOWM89_OK) state->fullscreen = 1;
    }

    r = cfg->visible ? howm89_window_show(state->window) : howm89_window_hide(state->window);
    if (r != HOWM89_OK && r != HOWM89_ERROR_NOT_SUPPORTED) return 0;
    return 1;
}

static int prlp2d_howlund89_destroy_window(void *user)
{
    PRLP2DHowlundWindow89 *state;
    state = (PRLP2DHowlundWindow89 *)user;
    if (!state) return 0;
    if (state->window) howm89_window_destroy(state->window);
    state->window = 0;
    state->fullscreen = 0;
    state->created = 0;
    return 1;
}

static int prlp2d_howlund89_query_client_size(void *user, int *out_width, int *out_height)
{
    PRLP2DHowlundWindow89 *state;
    state = (PRLP2DHowlundWindow89 *)user;
    if (!state || !state->window || !out_width || !out_height) return 0;
    return howm89_window_get_size(state->window, out_width, out_height) == HOWM89_OK ? 1 : 0;
}

void prlp2d_howlund89_init(PRLP2DHowlundWindow89 *state)
{
    if (!state) return;
    memset(state, 0, sizeof(*state));
}

void prlp2d_howlund89_make_provider(PRLP2DHowlundWindow89 *state, gwc89_provider *out_provider)
{
    if (!out_provider) return;
    memset(out_provider, 0, sizeof(*out_provider));
    out_provider->user = state;
    out_provider->create_window = prlp2d_howlund89_create_window;
    out_provider->apply_window = prlp2d_howlund89_apply_window;
    out_provider->destroy_window = prlp2d_howlund89_destroy_window;
    out_provider->query_client_size = prlp2d_howlund89_query_client_size;
}

void *prlp2d_howlund89_native_handle(PRLP2DHowlundWindow89 *state)
{
    if (!state || !state->window) return 0;
    return howm89_window_get_native_handle(state->window);
}

HOWM89_Window *prlp2d_howlund89_window(PRLP2DHowlundWindow89 *state)
{
    if (!state) return 0;
    return state->window;
}
