#include "../gth.h"
#include <stdio.h>

/* Example: game-style pipeline with dependencies + frame barrier */

typedef struct World { int step; } World;

static void broadphase(void* p) { World* w=(World*)p; w->step += 1; }
static void narrowphase(void* p) { World* w=(World*)p; w->step += 2; }
static void solve(void* p) { World* w=(World*)p; w->step += 4; }

int main(void) {
    gth_config cfg = gth_config_default();
    cfg.worker_count = 4;
    gth_context* ctx = gth_create(&cfg);

    {
        int frame;
        World w;
        w.step = 0;

        for (frame = 0; frame < 3; frame++) {
            gth_group* frame_barrier = gth_group_create(ctx);

            /* Root task */
            gth_task* A = gth_submit(ctx, broadphase, &w);

            /* Continuations */
            gth_task* B = gth_then(ctx, A, narrowphase, &w);
            gth_task* C = gth_then(ctx, B, solve, &w);

            /* Wait for end-of-pipeline. Group version: submit final completion to group. */
            gth_group_add(ctx, frame_barrier, 1);
            /* A simple "waiter" task that waits for C then signals group is done: */
            /* In real engines, you'd just gth_task_wait on main thread, or build a larger graph. */
            gth_task_wait(ctx, C);
            gth_group_done(ctx, frame_barrier);

            gth_group_wait(ctx, frame_barrier);
            gth_group_destroy(ctx, frame_barrier);

            gth_task_release(ctx, A);
            gth_task_release(ctx, B);
            gth_task_release(ctx, C);

            /* Main-thread commit stage would go here */
            printf("frame %d, world.step=%d\n", frame, w.step);
        }
    }

    gth_wait_idle(ctx);
    gth_destroy(ctx);
    return 0;
}
