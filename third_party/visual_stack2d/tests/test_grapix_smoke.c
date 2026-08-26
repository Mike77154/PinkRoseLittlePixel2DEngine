#include <string.h>

#include "phase3_test_common.h"
#include "gr_apix.h"

typedef struct CaptureState {
    int submit_count;
    int clear_count;
    int primitive_count;
    int layer_count;
    GR_CommandType last_type;
} CaptureState;

static void capture_submit(void *user_data, const GR_Command *cmd)
{
    CaptureState *state;

    state = (CaptureState*)user_data;
    if (!state || !cmd) {
        return;
    }

    state->submit_count += 1;
    state->last_type = cmd->type;

    if (cmd->type == GR_CMD_CLEAR) {
        state->clear_count += 1;
    } else if (cmd->type == GR_CMD_PRIMITIVE) {
        state->primitive_count += 1;
    } else if (cmd->type == GR_CMD_SET_LAYER) {
        state->layer_count += 1;
    }
}

static int capture_get_caps(void *user_data, GR_Caps *out_caps)
{
    (void)user_data;
    if (!out_caps) {
        return 0;
    }

    gr_caps_make_framebuffer(out_caps);
    out_caps->supports_text = 0;
    out_caps->supports_scissor = 1;
    out_caps->supports_textures = 1;
    return 1;
}

int main(void)
{
    GR_ContextConfig cfg;
    CaptureState capture;
    GR_Context *ctx;
    GR_Caps caps;
    GR_Color white;
    GR_Result r;

    memset(&cfg, 0, sizeof(cfg));
    memset(&capture, 0, sizeof(capture));

    cfg.width = 64;
    cfg.height = 48;
    cfg.submit = capture_submit;
    cfg.user_data = &capture;
    cfg.get_caps = capture_get_caps;
    cfg.caps = (const GR_Caps*)0;
    cfg.fallback_policy = GR_FALLBACK_AUTO;
    cfg.initial_cmd_capacity = 16;
    cfg.initial_arena_capacity = 256;
    cfg.allocator.user = (void*)0;
    cfg.allocator.alloc = (GR_AllocFn)0;
    cfg.allocator.realloc = (GR_ReallocFn)0;
    cfg.allocator.free = (GR_FreeFn)0;

    ctx = gr_create_context_ex(&cfg);
    TEST_ASSERT(ctx != (GR_Context*)0);

    TEST_ASSERT(gr_get_caps(ctx, &caps) == GR_OK);
    TEST_ASSERT_EQ_INT(0, caps.supports_text);

    TEST_ASSERT(gr_set_fallback_policy(ctx, GR_FALLBACK_STRICT) == GR_OK);
    white.value = GR_COLOR_VALUE_RGBA(255, 255, 255, 255);
    r = gr_draw_text(ctx, "hola", 1, 2, white);
    TEST_ASSERT_EQ_INT(GR_ERR_UNSUPPORTED, r);

    TEST_ASSERT(gr_set_fallback_policy(ctx, GR_FALLBACK_AUTO) == GR_OK);
    gr_clear(ctx, white);
    TEST_ASSERT(gr_fill_rect(ctx, 4, 5, 6, 7, white) == GR_OK);
    TEST_ASSERT(gr_set_layer(ctx, 2) == GR_OK);
    gr_present(ctx);

    TEST_ASSERT(capture.submit_count >= 3);
    TEST_ASSERT_EQ_INT(1, capture.clear_count);
    TEST_ASSERT_EQ_INT(1, capture.primitive_count);
    TEST_ASSERT_EQ_INT(1, capture.layer_count);
    TEST_ASSERT_EQ_INT(GR_CMD_SET_LAYER, capture.last_type);

    gr_destroy_context(ctx);
    phase3_test_pass("gr-apix smoke");
    return 0;
}
