#include <stdlib.h>
#include <string.h>

#include "phase3_test_common.h"
#include "render_pc.h"
#include "render_console.h"
#include "rendimental_internal.h"
#include "rendimental_backend.h"

typedef struct AllocStats {
    int alloc_count;
    int free_count;
    int live_count;
} AllocStats;

static void *counting_malloc(void *user, size_t size)
{
    AllocStats *stats;
    void *ptr;

    stats = (AllocStats*)user;
    ptr = malloc(size ? size : 1U);
    if (ptr && stats) {
        stats->alloc_count += 1;
        stats->live_count += 1;
    }
    return ptr;
}

static void counting_free(void *user, void *ptr)
{
    AllocStats *stats;

    stats = (AllocStats*)user;
    if (ptr && stats) {
        stats->free_count += 1;
        stats->live_count -= 1;
    }
    free(ptr);
}

int main(void)
{
    AllocStats stats;
    Ren_Allocator alloc;
    RenderPC_Config pc_cfg;
    RenderConsole_Config console_cfg;
    RenderPC *pc;
    RenderConsole *console;
    Ren_SoftFB_View view;

    memset(&stats, 0, sizeof(stats));
    alloc.malloc_fn = counting_malloc;
    alloc.free_fn = counting_free;
    alloc.user = &stats;
    ren__allocator_set(&alloc);

    TEST_ASSERT_EQ_PTR((void*)0,
                       ren_get_registered_gfx_backend(REN_GFX_BACKEND_GRAPIX_GL));
    TEST_ASSERT(ren_get_registered_gfx_backend(REN_GFX_BACKEND_SOFT_FB) != (const Ren_GfxVTable*)0);

    memset(&pc_cfg, 0, sizeof(pc_cfg));
    pc_cfg.title = "phase3-pc";
    pc_cfg.width = 64;
    pc_cfg.height = 48;
    pc_cfg.fullscreen = 0;
    pc_cfg.vsync = 0;
    pc_cfg.win_backend = REN_WIN_BACKEND_DEFAULT;
    pc_cfg.gfx_backend = REN_GFX_BACKEND_SOFT_FB;

    pc = renderpc_create(&pc_cfg);
    TEST_ASSERT(pc != (RenderPC*)0);
    TEST_ASSERT_EQ_INT(REN_OK, ren_softfb_get_view(renderpc_get_instance(pc), &view));
    TEST_ASSERT_EQ_INT(64, view.width);
    TEST_ASSERT_EQ_INT(48, view.height);
    renderpc_destroy(pc);
    TEST_ASSERT_EQ_INT(0, stats.live_count);

    memset(&console_cfg, 0, sizeof(console_cfg));
    console_cfg.width = 32;
    console_cfg.height = 24;
    console_cfg.win_backend = REN_WIN_BACKEND_DEFAULT;
    console_cfg.gfx_backend = REN_GFX_BACKEND_SOFT_FB;
    console_cfg.vsync = 0;

    console = renderconsole_create(&console_cfg);
    TEST_ASSERT(console != (RenderConsole*)0);
    TEST_ASSERT_EQ_INT(REN_OK, ren_softfb_get_view(renderconsole_get_instance(console), &view));
    TEST_ASSERT_EQ_INT(32, view.width);
    TEST_ASSERT_EQ_INT(24, view.height);
    renderconsole_destroy(console);

    TEST_ASSERT(stats.alloc_count > 0);
    TEST_ASSERT_EQ_INT(stats.alloc_count, stats.free_count);
    TEST_ASSERT_EQ_INT(0, stats.live_count);

    ren__allocator_set((const Ren_Allocator*)0);
    phase3_test_pass("rendimental frontends");
    return 0;
}
