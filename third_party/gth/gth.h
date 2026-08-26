#ifndef GTH_H
#define GTH_H

/* Robust job system / thread pool for Linux + macOS (32/64), C89.
   - pthread backend
   - work stealing (locked deques)
   - futures (task handles), wait groups, dependencies, parallel-for
   - custom allocators supported

   Design goals:
   - predictable behavior (no busy-wait; workers sleep)
   - safe defaults + optional "main thread helps" pumping
   - general-purpose (UI/design apps, tools, game engines)

   License: You can paste this into your project. If you need MIT/BSD headers, tell me. */

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct gth_context gth_context;
typedef struct gth_task    gth_task;
typedef struct gth_group   gth_group;

/* Task payload */
typedef void (*gth_task_fn)(void* user);

/* Allocator hooks */
typedef void* (*gth_malloc_fn)(size_t size, void* ud);
typedef void  (*gth_free_fn)(void* ptr, void* ud);

typedef struct gth_config {
    /* Number of worker threads.
       - 0: no background threads (you must call gth_pump / waits will pump)
       - N>0: background threads will run tasks */
    int worker_count;

    /* If non-zero: gth_task_wait / gth_group_wait / gth_wait_idle will execute
       some queued tasks on the calling thread to improve throughput and avoid
       deadlocks in graph-heavy workloads. */
    int enable_main_help;

    /* Initial capacities (grow dynamically if needed) */
    int local_queue_initial_cap;   /* per-worker deque (suggest 256..4096) */
    int global_queue_initial_cap;  /* global queue (suggest 1024..16384) */

    /* Pool block sizes (allocated as needed) */
    int task_block_size; /* tasks per block (suggest 1024+) */
    int edge_block_size; /* dependency edges per block (suggest 2048+) */

    /* Custom allocator (optional).
       If malloc_fn/free_fn are NULL, defaults to malloc/free. */
    gth_malloc_fn malloc_fn;
    gth_free_fn   free_fn;
    void*         alloc_ud;
} gth_config;

/* Returns a good default config for most apps/engines. */
gth_config gth_config_default(void);

/* Create/destroy context */
gth_context* gth_create(const gth_config* cfg);
void         gth_destroy(gth_context* ctx);

/* Introspection */
int gth_worker_count(gth_context* ctx);

/* ---------------- Tasks (futures) ---------------- */

/* Convenience: create + kick immediately (no dependencies). Returns handle. */
gth_task* gth_submit(gth_context* ctx, gth_task_fn fn, void* user);

/* Advanced graph:
   1) create tasks (not scheduled yet)
   2) add prerequisites
   3) kick tasks (schedule if ready, otherwise waits for prereqs) */
gth_task* gth_task_create(gth_context* ctx, gth_task_fn fn, void* user);

/* Add dependency: task depends on prereq.
   Contract: gth_task_add_prereq is only valid BEFORE gth_task_kick(task).
   Returns 1 on success, 0 on failure. */
int gth_task_add_prereq(gth_context* ctx, gth_task* task, gth_task* prereq);

/* Kick a task into the system. If all prereqs already satisfied, it will be queued.
   If it has remaining prereqs, it will be scheduled automatically once they finish.
   Returns 1 on success, 0 on failure. */
int gth_task_kick(gth_context* ctx, gth_task* task);

/* Continuation: B runs after A. Safe even if A is already done. */
gth_task* gth_then(gth_context* ctx, gth_task* after, gth_task_fn fn, void* user);

/* Reference counting for task handles.
   - gth_submit / gth_task_create return a handle with refcount=1.
   - You must call gth_task_release when you no longer need the handle.
   - If you call gth_task_retain, you must release the extra reference. */
void gth_task_retain(gth_context* ctx, gth_task* t);
void gth_task_release(gth_context* ctx, gth_task* t);

/* Best-effort cancellation: the task will still participate in the dependency graph,
   but when it becomes runnable it will "no-op" instead of running fn. */
void gth_task_cancel(gth_context* ctx, gth_task* t);

int  gth_task_is_done(gth_context* ctx, gth_task* t);
int  gth_task_is_canceled(gth_context* ctx, gth_task* t);

/* Wait for completion. If enable_main_help is on, this will pump tasks too. */
void gth_task_wait(gth_context* ctx, gth_task* t);

/* ---------------- Wait Groups (barriers) ---------------- */

gth_group* gth_group_create(gth_context* ctx);
void       gth_group_destroy(gth_context* ctx, gth_group* g);

void gth_group_add(gth_context* ctx, gth_group* g, int delta);
void gth_group_done(gth_context* ctx, gth_group* g);
void gth_group_wait(gth_context* ctx, gth_group* g);

/* Submit a "detached" task that decrements group on completion */
void gth_group_submit(gth_context* ctx, gth_group* g, gth_task_fn fn, void* user);

/* ---------------- Parallel For ---------------- */

typedef struct gth_range {
    int start;
    int end;   /* exclusive */
    void* user;
} gth_range;

typedef void (*gth_range_fn)(gth_range* r);

/* Splits [0..count) into chunks of size 'chunk' and runs fn on each range.
   If g_or_null != NULL, it will wait-group the work. If NULL, it creates an internal group. */
void gth_parallel_for(gth_context* ctx, gth_group* g_or_null,
                      int count, int chunk,
                      gth_range_fn fn, void* user);

/* ---------------- Pump / Idle ---------------- */

/* Execute up to max_tasks tasks on the calling thread.
   - If max_tasks <= 0: runs until no work is immediately available.
   Returns number of tasks executed. */
int gth_pump(gth_context* ctx, int max_tasks);

/* Wait until the system becomes idle: no queued/running tasks remain. */
void gth_wait_idle(gth_context* ctx);

#ifdef __cplusplus
}
#endif

#endif /* GTH_H */
