#include <string.h>

#include "phase3_test_common.h"
#include "vs2d_visual_stack.h"

#define TEST_W 64
#define TEST_H 48

static unsigned char g_gr_mem[96UL * 1024UL];
static unsigned char g_ren_mem[(TEST_W * TEST_H * 4UL) + (16UL * 1024UL)];
static unsigned char g_tex_mem[16UL * 1024UL];
static unsigned char g_tex_rgba[4 * 4 * 4];

static void make_test_texture(void)
{
    int i;
    for (i = 0; i < (int)sizeof(g_tex_rgba); i += 4) {
        g_tex_rgba[i + 0] = 255;
        g_tex_rgba[i + 1] = 255;
        g_tex_rgba[i + 2] = 255;
        g_tex_rgba[i + 3] = 255;
    }
}

static int setup_stack(VS2D_Stack *stack)
{
    VS2D_Config cfg;
    VS2D_Memory mem;

    vs2d_config_init(&cfg);
    cfg.logical_width = TEST_W;
    cfg.logical_height = TEST_H;
    cfg.initial_cmd_capacity = 64;
    cfg.initial_cmd_arena_bytes = 8UL * 1024UL;
    cfg.max_textures = 4;

    mem.gr_memory = g_gr_mem;
    mem.gr_memory_size = (unsigned long)sizeof(g_gr_mem);
    mem.ren_memory = g_ren_mem;
    mem.ren_memory_size = (unsigned long)sizeof(g_ren_mem);
    mem.texture_memory = g_tex_mem;
    mem.texture_memory_size = (unsigned long)sizeof(g_tex_mem);

    return vs2d_stack_init(stack, &cfg, &mem);
}

static VS2D_TextureSlot *find_slot(VS2D_Stack *stack, GR_TexId tex_id)
{
    unsigned short i;

    if (!stack || tex_id <= 0) {
        return (VS2D_TextureSlot*)0;
    }

    for (i = 0; i < stack->texture_bank.active_limit; ++i) {
        if (stack->texture_bank.slots[i].in_use && stack->texture_bank.slots[i].tex_id == tex_id) {
            return &stack->texture_bank.slots[i];
        }
    }

    return (VS2D_TextureSlot*)0;
}

int main(void)
{
    VS2D_Stack stack;
    GR_Context *gr;
    GRX_Context *grx;
    GR_Caps caps;
    GR_Color clear_color;
    GR_Color draw_color;
    GR_Color white;
    GR_TexId tex1;
    GR_TexId tex2;
    VS2D_TextureSlot *slot;
    unsigned long saved_offset;
    unsigned long rgba;
    gr_num m[6];

    memset(&stack, 0, sizeof(stack));
    make_test_texture();

    TEST_ASSERT(setup_stack(&stack) != 0);
    gr = vs2d_stack_gr(&stack);
    grx = vs2d_stack_grx(&stack);

    TEST_ASSERT(gr != (GR_Context*)0);
    TEST_ASSERT(grx != (GRX_Context*)0);
    TEST_ASSERT(vs2d_stack_ren(&stack) != (Ren_Instance*)0);
    TEST_ASSERT_EQ_PTR(gr, grx_get_internal_gr_context(grx));
    TEST_ASSERT_EQ_PTR(vs2d_stack_ren(&stack), grx_get_internal_ren_instance(grx));

    TEST_ASSERT_EQ_INT(GR_OK, gr_get_caps(gr, &caps));
    TEST_ASSERT_EQ_INT(0, caps.supports_text);
    TEST_ASSERT_EQ_INT(0, caps.supports_scale);
    TEST_ASSERT_EQ_INT(0, caps.supports_rotate);
    TEST_ASSERT_EQ_INT(0, caps.supports_affine);
    TEST_ASSERT_EQ_INT(1, caps.supports_textures);
    TEST_ASSERT_EQ_INT(4, vs2d_stack_texture_limit(&stack));
    TEST_ASSERT(vs2d_stack_texture_hard_cap() >= vs2d_stack_texture_limit(&stack));

    TEST_ASSERT_EQ_INT(GR_OK, gr_set_fallback_policy(gr, GR_FALLBACK_STRICT));
    white.value = GR_COLOR_VALUE_RGBA(255, 255, 255, 255);
    TEST_ASSERT_EQ_INT(GR_ERR_UNSUPPORTED, gr_draw_text(gr, "x", 0, 0, white));
    TEST_ASSERT_EQ_INT(GR_ERR_UNSUPPORTED, gr_last_error(gr));
    gr_clear_error(gr);
    TEST_ASSERT_EQ_INT(GR_OK, gr_set_fallback_policy(gr, GR_FALLBACK_AUTO));

    clear_color.value = GR_COLOR_VALUE_RGBA(0, 0, 0, 255);
    draw_color.value = GR_COLOR_VALUE_RGBA(255, 0, 0, 255);
    TEST_ASSERT_EQ_INT(GRX_OK, vs2d_stack_begin_frame(&stack));
    gr_clear(gr, clear_color);
    gr_transform_identity(m);
    gr_transform_translate(m,
                           (gr_num)(2L << GR_FIXED_SHIFT),
                           (gr_num)(3L << GR_FIXED_SHIFT));
    TEST_ASSERT_EQ_INT(GR_OK, gr_set_transform(gr, m));
    TEST_ASSERT_EQ_INT(GR_OK, gr_fill_rect(gr, 0, 0, 2, 2, draw_color));
    TEST_ASSERT_EQ_INT(GRX_OK, vs2d_stack_end_frame(&stack));
    TEST_ASSERT(img_read_pixel(vs2d_stack_target(&stack), 2, 3, &rgba) == IMG_OK);
    TEST_ASSERT_EQ_ULONG(IMG_RGBA(255, 0, 0, 255), rgba);
    TEST_ASSERT(img_read_pixel(vs2d_stack_target(&stack), 0, 0, &rgba) == IMG_OK);
    TEST_ASSERT_EQ_ULONG(IMG_RGBA(0, 0, 0, 255), rgba);

    TEST_ASSERT_EQ_INT(GRX_OK, vs2d_stack_begin_frame(&stack));
    gr_clear(gr, clear_color);
    TEST_ASSERT_EQ_INT(GR_OK, gr_set_layer(gr, 7));
    TEST_ASSERT_EQ_INT(GRX_OK, vs2d_stack_end_frame(&stack));
    TEST_ASSERT_EQ_INT(VS2D_STATUS_WARN_LAYER_IGNORED, vs2d_stack_last_warning(&stack));
    TEST_ASSERT_EQ_INT(7, stack.render.current_layer);
    TEST_ASSERT(stack.runtime.ignored_layer_commands > 0UL);

    TEST_ASSERT_EQ_INT(GRX_OK, vs2d_stack_begin_frame(&stack));
    tex1 = gr_tex_create(gr, 4, 4, GR_PIXFMT_RGBA8888, g_tex_rgba, 16);
    TEST_ASSERT(tex1 > 0);
    TEST_ASSERT_EQ_INT(GRX_OK, vs2d_stack_end_frame(&stack));
    slot = find_slot(&stack, tex1);
    TEST_ASSERT(slot != (VS2D_TextureSlot*)0);
    saved_offset = slot->storage_offset;

    TEST_ASSERT_EQ_INT(GRX_OK, vs2d_stack_begin_frame(&stack));
    TEST_ASSERT_EQ_INT(GR_OK, gr_tex_destroy(gr, tex1));
    TEST_ASSERT_EQ_INT(GRX_OK, vs2d_stack_end_frame(&stack));
    TEST_ASSERT(find_slot(&stack, tex1) == (VS2D_TextureSlot*)0);

    TEST_ASSERT_EQ_INT(GRX_OK, vs2d_stack_begin_frame(&stack));
    tex2 = gr_tex_create(gr, 4, 4, GR_PIXFMT_RGBA8888, g_tex_rgba, 16);
    TEST_ASSERT(tex2 > 0);
    TEST_ASSERT_EQ_INT(GRX_OK, vs2d_stack_end_frame(&stack));
    slot = find_slot(&stack, tex2);
    TEST_ASSERT(slot != (VS2D_TextureSlot*)0);
    TEST_ASSERT_EQ_ULONG(saved_offset, slot->storage_offset);

    TEST_ASSERT_EQ_INT(GRX_OK, vs2d_stack_begin_frame(&stack));
    TEST_ASSERT_EQ_INT(GR_OK,
                       gr_draw_sprite_ex(gr,
                                         tex2 + 999,
                                         1,
                                         1,
                                         4,
                                         4,
                                         0,
                                         0,
                                         4,
                                         4,
                                         white,
                                         0));
    TEST_ASSERT_EQ_INT(GRX_ERR_BACKEND_FAILURE, vs2d_stack_end_frame(&stack));
    TEST_ASSERT_EQ_INT(VS2D_STATUS_ERR_TEXTURE_NOT_FOUND, vs2d_stack_last_error(&stack));
    vs2d_stack_clear_status(&stack);
    TEST_ASSERT_EQ_INT(VS2D_STATUS_OK, vs2d_stack_last_error(&stack));

    vs2d_stack_shutdown(&stack);
    phase3_test_pass("vs2d regressions");
    return 0;
}
