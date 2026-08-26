#include "../gth.h"
#include <stdio.h>

/* Example: design tool / DCC app pattern
   - UI thread stays responsive
   - long ops are tasks
   - UI thread pumps a bit each tick (optional) */

typedef struct ImportState {
    int progress;
    int done;
} ImportState;

static void heavy_import(void* p) {
    ImportState* s = (ImportState*)p;
    /* pretend heavy work */
    int i;
    for (i = 0; i < 10000000; i++) { /* spin */
        if ((i % 2000000) == 0) s->progress += 20;
    }
    s->done = 1;
}

int main(void) {
    gth_config cfg = gth_config_default();
    cfg.worker_count = 2;
    cfg.enable_main_help = 1;

    gth_context* ctx = gth_create(&cfg);

    {
        ImportState st;
        gth_task* import_task;

        st.progress = 0;
        st.done = 0;

        import_task = gth_submit(ctx, heavy_import, &st);

        /* Fake UI loop */
        while (!gth_task_is_done(ctx, import_task)) {
            /* UI tick: process input, render UI, etc... */
            printf("UI tick: progress=%d%%\n", st.progress);

            /* Optional: help executing tasks to reduce total latency */
            gth_pump(ctx, 8);
        }

        gth_task_wait(ctx, import_task);
        gth_task_release(ctx, import_task);

        printf("Import finished. progress=%d done=%d\n", st.progress, st.done);
    }

    gth_wait_idle(ctx);
    gth_destroy(ctx);
    return 0;
}
