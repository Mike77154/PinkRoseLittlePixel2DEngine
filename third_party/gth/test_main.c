
#include "gth.h"
#include <stdio.h>

typedef struct payload { int x; } payload;

static void job1(void* p) {
    payload* pl = (payload*)p;
    pl->x += 1;
}

static void range_job(gth_range* r) {
    int i;
    int* arr = (int*)r->user;
    for (i = r->start; i < r->end; i++) arr[i] += 1;
}

int main(void) {
    gth_config cfg = gth_config_default();
    cfg.worker_count = 2;
    gth_context* ctx = gth_create(&cfg);
    payload p; 
    gth_task* t;
    gth_group* g;
    int arr[100];
    int i;

    p.x = 0;
    t = gth_submit(ctx, job1, &p);
    gth_task_wait(ctx, t);
    gth_task_release(ctx, t);

    for (i = 0; i < 100; i++) arr[i] = 0;

    g = gth_group_create(ctx);
    gth_parallel_for(ctx, g, 100, 16, range_job, arr);
    gth_group_wait(ctx, g);
    gth_group_destroy(ctx, g);

    for (i = 0; i < 100; i++) if (arr[i] != 1) { printf("bad %d\n", i); return 2; }

    gth_wait_idle(ctx);
    gth_destroy(ctx);
    printf("ok %d\n", p.x);
    return 0;
}
