#include <string.h>

#include "phase3_test_common.h"
#include "graphic_receival.h"

typedef struct DummySurfaceState {
    int begin_count;
    int end_count;
    int present_count;
    int current_count;
    int width;
    int height;
} DummySurfaceState;

static void dummy_get_size(GRX_Surface *s, int *out_w, int *out_h)
{
    DummySurfaceState *state;

    state = s ? (DummySurfaceState*)s->user : (DummySurfaceState*)0;
    if (out_w) *out_w = state ? state->width : 0;
    if (out_h) *out_h = state ? state->height : 0;
}

static void dummy_begin_frame(GRX_Surface *s)
{
    DummySurfaceState *state;
    state = s ? (DummySurfaceState*)s->user : (DummySurfaceState*)0;
    if (state) state->begin_count += 1;
}

static void dummy_end_frame(GRX_Surface *s)
{
    DummySurfaceState *state;
    state = s ? (DummySurfaceState*)s->user : (DummySurfaceState*)0;
    if (state) state->end_count += 1;
}

static void dummy_present(GRX_Surface *s)
{
    DummySurfaceState *state;
    state = s ? (DummySurfaceState*)s->user : (DummySurfaceState*)0;
    if (state) state->present_count += 1;
}

static void dummy_make_current(GRX_Surface *s)
{
    DummySurfaceState *state;
    state = s ? (DummySurfaceState*)s->user : (DummySurfaceState*)0;
    if (state) state->current_count += 1;
}

int main(void)
{
    GRX_Config cfg;
    GRX_Surface surface;
    GRX_SurfaceVTable vt;
    DummySurfaceState state;
    GRX_Context *ctx;
    GRX_Result r;
    int gr_marker;
    int ren_marker;
    int host_marker;

    memset(&cfg, 0, sizeof(cfg));
    memset(&surface, 0, sizeof(surface));
    memset(&vt, 0, sizeof(vt));
    memset(&state, 0, sizeof(state));

    grx_config_init(&cfg);
    cfg.logical_width = 64;
    cfg.logical_height = 48;

    state.width = 64;
    state.height = 48;
    vt.get_size = dummy_get_size;
    vt.begin_frame = dummy_begin_frame;
    vt.end_frame = dummy_end_frame;
    vt.present = dummy_present;
    vt.make_current = dummy_make_current;

    surface.user = &state;
    surface.vt = &vt;

    r = grx_create(&cfg, &surface, &ctx);
    TEST_ASSERT_EQ_INT(GRX_OK, r);
    TEST_ASSERT(ctx != (GRX_Context*)0);

    TEST_ASSERT_EQ_PTR((void*)0, grx_get_internal_gr_context(ctx));
    TEST_ASSERT_EQ_PTR((void*)0, grx_get_internal_ren_instance(ctx));
    TEST_ASSERT_EQ_PTR((void*)0, grx_get_internal_host_handle(ctx));

    TEST_ASSERT_EQ_INT(GRX_OK, grx_set_internal_handles(ctx, &gr_marker, &ren_marker, &host_marker));
    TEST_ASSERT_EQ_PTR(&gr_marker, grx_get_internal_gr_context(ctx));
    TEST_ASSERT_EQ_PTR(&ren_marker, grx_get_internal_ren_instance(ctx));
    TEST_ASSERT_EQ_PTR(&host_marker, grx_get_internal_host_handle(ctx));

    TEST_ASSERT_EQ_INT(GRX_OK, grx_begin_frame(ctx));
    TEST_ASSERT_EQ_INT(1, state.current_count);
    TEST_ASSERT_EQ_INT(1, state.begin_count);
    TEST_ASSERT_EQ_INT(GRX_OK, grx_end_frame(ctx));
    TEST_ASSERT_EQ_INT(1, state.end_count);
    TEST_ASSERT_EQ_INT(1, state.present_count);

    grx_destroy(ctx);
    phase3_test_pass("grv handles");
    return 0;
}
