/* gth.c - implementation (pthreads), C89 */

#include "gth.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

/* Optional CPU count for defaults */
#if defined(__APPLE__)
#include <sys/types.h>
#include <sys/sysctl.h>
#elif defined(__linux__)
#include <unistd.h>
#endif

/* ---------------- Internal Sync Primitives ---------------- */

typedef struct gth_mutex_i {
    pthread_mutex_t m;
} gth_mutex_i;

typedef struct gth_cond_i {
    pthread_cond_t c;
} gth_cond_i;

/* Counting semaphore (mutex+cond+count) */
typedef struct gth_sema_i {
    gth_mutex_i lock;
    gth_cond_i  cond;
    int count;
} gth_sema_i;

static int gth__mutex_init(gth_mutex_i* m) {
    if (!m) return 0;
    return pthread_mutex_init(&m->m, 0) == 0;
}

static void gth__mutex_destroy(gth_mutex_i* m) {
    if (!m) return;
    pthread_mutex_destroy(&m->m);
}

static void gth__mutex_lock(gth_mutex_i* m) {
    pthread_mutex_lock(&m->m);
}

static void gth__mutex_unlock(gth_mutex_i* m) {
    pthread_mutex_unlock(&m->m);
}

static int gth__cond_init(gth_cond_i* c) {
    if (!c) return 0;
    return pthread_cond_init(&c->c, 0) == 0;
}

static void gth__cond_destroy(gth_cond_i* c) {
    if (!c) return;
    pthread_cond_destroy(&c->c);
}

static void gth__cond_wait(gth_cond_i* c, gth_mutex_i* m) {
    pthread_cond_wait(&c->c, &m->m);
}

static void gth__cond_signal(gth_cond_i* c) {
    pthread_cond_signal(&c->c);
}

static void gth__cond_broadcast(gth_cond_i* c) {
    pthread_cond_broadcast(&c->c);
}

static int gth__sema_init(gth_sema_i* s) {
    if (!s) return 0;
    if (!gth__mutex_init(&s->lock)) return 0;
    if (!gth__cond_init(&s->cond)) { gth__mutex_destroy(&s->lock); return 0; }
    s->count = 0;
    return 1;
}

static void gth__sema_destroy(gth_sema_i* s) {
    if (!s) return;
    gth__cond_destroy(&s->cond);
    gth__mutex_destroy(&s->lock);
}

static void gth__sema_post(gth_sema_i* s) {
    gth__mutex_lock(&s->lock);
    s->count += 1;
    gth__cond_signal(&s->cond);
    gth__mutex_unlock(&s->lock);
}

static void gth__sema_wait(gth_sema_i* s) {
    gth__mutex_lock(&s->lock);
    while (s->count == 0) gth__cond_wait(&s->cond, &s->lock);
    s->count -= 1;
    gth__mutex_unlock(&s->lock);
}

static int gth__sema_trywait(gth_sema_i* s) {
    int ok;
    gth__mutex_lock(&s->lock);
    ok = (s->count > 0);
    if (ok) s->count -= 1;
    gth__mutex_unlock(&s->lock);
    return ok;
}

/* ---------------- Memory Helpers ---------------- */

struct gth_context; /* forward */

static void* gth__malloc_default(size_t sz, void* ud) {
    (void)ud;
    return malloc(sz);
}

static void gth__free_default(void* p, void* ud) {
    (void)ud;
    free(p);
}

static void* gth__alloc(struct gth_context* ctx, size_t sz);
static void  gth__free(struct gth_context* ctx, void* p);

/* ---------------- Task Graph Structures ---------------- */

typedef struct gth_edge {
    gth_task* to;
    struct gth_edge* next;
} gth_edge;

struct gth_group {
    gth_mutex_i lock;
    gth_cond_i  cond;
    int count;
};

enum {
    GTH_TASK_NEW = 0,
    GTH_TASK_WAITING = 1,
    GTH_TASK_READY = 2,
    GTH_TASK_RUNNING = 3,
    GTH_TASK_DONE = 4
};

struct gth_task {
    gth_task_fn fn;
    void* user;

    int kicked;
    int cancel;          /* best-effort */
    int state;

    int remaining_prereqs; /* decreases to 0 */

    gth_edge* out;         /* dependents list */

    gth_group* group;      /* optional: decrement on completion */

    gth_mutex_i lock;
    gth_cond_i  done_cond;
    int done;
    int canceled;

    int refcount;

    struct gth_task* next_free; /* pool free list */
};

/* Pools are grown in blocks and recycled via freelists.
   We keep a list of allocated blocks for a clean destroy. */
enum {
    GTH_BLOCK_TASKS = 1,
    GTH_BLOCK_EDGES = 2
};

typedef struct gth_block {
    void* mem;
    int kind;
    int count; /* number of elements (tasks or edges) */
    struct gth_block* next;
} gth_block;

/* ---------------- Work Queues ---------------- */

typedef struct gth_queue {
    gth_task** buf;
    int cap;
    int head;
    int tail;
    int count;
    gth_mutex_i lock;
} gth_queue;

typedef struct gth_deque {
    gth_task** buf;
    int cap;
    int top;
    int bottom;
    int count;
    gth_mutex_i lock;
} gth_deque;

static int gth__queue_init(struct gth_context* ctx, gth_queue* q, int initial_cap);
static void gth__queue_destroy(struct gth_context* ctx, gth_queue* q);
static int gth__queue_push(struct gth_context* ctx, gth_queue* q, gth_task* t);
static int gth__queue_pop(gth_queue* q, gth_task** out);

static int gth__deque_init(struct gth_context* ctx, gth_deque* d, int initial_cap);
static void gth__deque_destroy(struct gth_context* ctx, gth_deque* d);
static int gth__deque_push_bottom(struct gth_context* ctx, gth_deque* d, gth_task* t);
static int gth__deque_pop_bottom(gth_deque* d, gth_task** out);
static int gth__deque_steal_top(gth_deque* d, gth_task** out);

/* ---------------- Workers / Context ---------------- */

typedef struct gth_worker {
    int index;
    pthread_t thread;
    gth_deque dq;
} gth_worker;

struct gth_context {
    gth_config cfg;

    gth_malloc_fn malloc_fn;
    gth_free_fn   free_fn;
    void*         alloc_ud;

    int worker_n;
    gth_worker* workers;

    /* global queue (fallback) */
    gth_queue global_q;

    /* work semaphore = number of runnable tasks available */
    gth_sema_i work_sema;

    /* stop flag */
    gth_mutex_i stop_lock;
    int stop;

    /* round-robin submit for non-worker threads */
    gth_mutex_i rr_lock;
    int rr;

    /* TLS: stores (index+1) as void* (Linux/macOS are ILP32/LP64, so long is safe) */
    pthread_key_t tls_key;
    int tls_ready;

    /* idle tracking (inflight runnable tasks: queued or running) */
    gth_mutex_i inflight_lock;
    gth_cond_i  inflight_cond;
    int inflight;

    /* pools */
    gth_mutex_i pool_lock;
    gth_task* free_tasks;
    gth_edge* free_edges;
    gth_block* blocks;
};

/* ---------------- Small Platform Helpers ---------------- */

static int gth__cpu_count(void) {
#if defined(__APPLE__)
    int ncpu = 0;
    size_t sz = sizeof(ncpu);
    int mib[2];
    mib[0] = CTL_HW;
    mib[1] = HW_NCPU;
    if (sysctl(mib, 2, &ncpu, &sz, 0, 0) != 0) ncpu = 0;
    if (ncpu <= 0) ncpu = 4;
    return ncpu;
#elif defined(__linux__)
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    if (n <= 0) return 4;
    return (int)n;
#else
    return 4;
#endif
}

gth_config gth_config_default(void) {
    gth_config c;
    int cpu;

    cpu = gth__cpu_count();

    c.worker_count = (cpu > 1) ? (cpu - 1) : 1;
    c.enable_main_help = 1;

    c.local_queue_initial_cap = 512;
    c.global_queue_initial_cap = 2048;

    c.task_block_size = 2048;
    c.edge_block_size = 4096;

    c.malloc_fn = 0;
    c.free_fn = 0;
    c.alloc_ud = 0;

    return c;
}

/* ---------------- Allocator Wrappers ---------------- */

static void* gth__alloc(struct gth_context* ctx, size_t sz) {
    if (ctx && ctx->malloc_fn) return ctx->malloc_fn(sz, ctx->alloc_ud);
    return gth__malloc_default(sz, 0);
}

static void gth__free(struct gth_context* ctx, void* p) {
    if (!p) return;
    if (ctx && ctx->free_fn) { ctx->free_fn(p, ctx->alloc_ud); return; }
    gth__free_default(p, 0);
}

/* ---------------- Pool Management ---------------- */

static void gth__blocks_push(struct gth_context* ctx, void* mem, int kind, int count) {
    gth_block* b;
    b = (gth_block*)gth__alloc(ctx, sizeof(*b));
    if (!b) return; /* worst-case leak */
    b->mem = mem;
    b->kind = kind;
    b->count = count;
    b->next = ctx->blocks;
    ctx->blocks = b;
}

/* Allocate a block of tasks and add to freelist */
static int gth__grow_tasks(struct gth_context* ctx) {
    int i;
    gth_task* arr;
    int n;
    size_t bytes;

    n = (ctx->cfg.task_block_size > 0) ? ctx->cfg.task_block_size : 1024;
    bytes = (size_t)n * sizeof(gth_task);

    arr = (gth_task*)gth__alloc(ctx, bytes);
    if (!arr) return 0;
    memset(arr, 0, bytes);

    gth__blocks_push(ctx, arr, GTH_BLOCK_TASKS, n);

    for (i = 0; i < n; i++) {
        gth_task* t;
        t = &arr[i];
        gth__mutex_init(&t->lock);
        gth__cond_init(&t->done_cond);
        t->refcount = 0;
        t->next_free = ctx->free_tasks;
        ctx->free_tasks = t;
    }
    return 1;
}

/* Allocate a block of edges and add to freelist */
static int gth__grow_edges(struct gth_context* ctx) {
    int i;
    gth_edge* arr;
    int n;
    size_t bytes;

    n = (ctx->cfg.edge_block_size > 0) ? ctx->cfg.edge_block_size : 2048;
    bytes = (size_t)n * sizeof(gth_edge);

    arr = (gth_edge*)gth__alloc(ctx, bytes);
    if (!arr) return 0;
    memset(arr, 0, bytes);

    gth__blocks_push(ctx, arr, GTH_BLOCK_EDGES, n);

    for (i = 0; i < n; i++) {
        arr[i].next = ctx->free_edges;
        ctx->free_edges = &arr[i];
    }
    return 1;
}

static gth_task* gth__task_alloc(struct gth_context* ctx) {
    gth_task* t;

    gth__mutex_lock(&ctx->pool_lock);
    if (!ctx->free_tasks) {
        if (!gth__grow_tasks(ctx)) { gth__mutex_unlock(&ctx->pool_lock); return 0; }
    }
    t = ctx->free_tasks;
    ctx->free_tasks = t->next_free;
    t->next_free = 0;
    gth__mutex_unlock(&ctx->pool_lock);

    /* reset fields */
    gth__mutex_lock(&t->lock);
    t->fn = 0;
    t->user = 0;
    t->kicked = 0;
    t->cancel = 0;
    t->state = GTH_TASK_NEW;
    t->remaining_prereqs = 0;
    t->out = 0;
    t->group = 0;
    t->done = 0;
    t->canceled = 0;
    t->refcount = 1;
    gth__mutex_unlock(&t->lock);

    return t;
}

static void gth__task_free(struct gth_context* ctx, gth_task* t) {
    if (!t) return;
    /* Assumes it's safe to free (done && refcount==0) */
    gth__mutex_lock(&ctx->pool_lock);
    t->next_free = ctx->free_tasks;
    ctx->free_tasks = t;
    gth__mutex_unlock(&ctx->pool_lock);
}

static gth_edge* gth__edge_alloc(struct gth_context* ctx) {
    gth_edge* e;

    gth__mutex_lock(&ctx->pool_lock);
    if (!ctx->free_edges) {
        if (!gth__grow_edges(ctx)) { gth__mutex_unlock(&ctx->pool_lock); return 0; }
    }
    e = ctx->free_edges;
    ctx->free_edges = e->next;
    e->next = 0;
    gth__mutex_unlock(&ctx->pool_lock);

    e->to = 0;
    return e;
}

static void gth__edge_free(struct gth_context* ctx, gth_edge* e) {
    if (!e) return;
    gth__mutex_lock(&ctx->pool_lock);
    e->next = ctx->free_edges;
    ctx->free_edges = e;
    gth__mutex_unlock(&ctx->pool_lock);
}

/* ---------------- Queue/Deque ---------------- */

static int gth__queue_init(struct gth_context* ctx, gth_queue* q, int initial_cap) {
    int cap;
    if (!q) return 0;
    cap = (initial_cap > 0) ? initial_cap : 1024;
    q->buf = (gth_task**)gth__alloc(ctx, (size_t)cap * sizeof(gth_task*));
    if (!q->buf) return 0;
    q->cap = cap;
    q->head = q->tail = q->count = 0;
    gth__mutex_init(&q->lock);
    return 1;
}

static void gth__queue_destroy(struct gth_context* ctx, gth_queue* q) {
    if (!q) return;
    gth__mutex_destroy(&q->lock);
    gth__free(ctx, q->buf);
    q->buf = 0;
    q->cap = q->head = q->tail = q->count = 0;
}

static int gth__queue_grow(struct gth_context* ctx, gth_queue* q) {
    int newcap, i;
    gth_task** nb;

    newcap = (q->cap > 0) ? (q->cap * 2) : 1024;
    nb = (gth_task**)gth__alloc(ctx, (size_t)newcap * sizeof(gth_task*));
    if (!nb) return 0;

    for (i = 0; i < q->count; i++) {
        int idx;
        idx = (q->head + i) % q->cap;
        nb[i] = q->buf[idx];
    }

    gth__free(ctx, q->buf);
    q->buf = nb;
    q->cap = newcap;
    q->head = 0;
    q->tail = q->count;
    return 1;
}

static int gth__queue_push(struct gth_context* ctx, gth_queue* q, gth_task* t) {
    gth__mutex_lock(&q->lock);
    if (q->count == q->cap) {
        if (!gth__queue_grow(ctx, q)) { gth__mutex_unlock(&q->lock); return 0; }
    }
    q->buf[q->tail] = t;
    q->tail = (q->tail + 1) % q->cap;
    q->count++;
    gth__mutex_unlock(&q->lock);
    return 1;
}

static int gth__queue_pop(gth_queue* q, gth_task** out) {
    int ok;
    ok = 0;
    gth__mutex_lock(&q->lock);
    if (q->count > 0) {
        *out = q->buf[q->head];
        q->head = (q->head + 1) % q->cap;
        q->count--;
        ok = 1;
    }
    gth__mutex_unlock(&q->lock);
    return ok;
}

/* Deque */

static int gth__deque_init(struct gth_context* ctx, gth_deque* d, int initial_cap) {
    int cap;
    if (!d) return 0;
    cap = (initial_cap > 0) ? initial_cap : 256;
    d->buf = (gth_task**)gth__alloc(ctx, (size_t)cap * sizeof(gth_task*));
    if (!d->buf) return 0;
    d->cap = cap;
    d->top = d->bottom = d->count = 0;
    gth__mutex_init(&d->lock);
    return 1;
}

static void gth__deque_destroy(struct gth_context* ctx, gth_deque* d) {
    if (!d) return;
    gth__mutex_destroy(&d->lock);
    gth__free(ctx, d->buf);
    d->buf = 0;
    d->cap = d->top = d->bottom = d->count = 0;
}

static int gth__deque_grow(struct gth_context* ctx, gth_deque* d) {
    int newcap, i;
    gth_task** nb;

    newcap = (d->cap > 0) ? (d->cap * 2) : 256;
    nb = (gth_task**)gth__alloc(ctx, (size_t)newcap * sizeof(gth_task*));
    if (!nb) return 0;

    for (i = 0; i < d->count; i++) {
        int idx;
        idx = (d->top + i) % d->cap;
        nb[i] = d->buf[idx];
    }

    gth__free(ctx, d->buf);
    d->buf = nb;
    d->cap = newcap;
    d->top = 0;
    d->bottom = d->count;
    return 1;
}

static int gth__deque_push_bottom(struct gth_context* ctx, gth_deque* d, gth_task* t) {
    gth__mutex_lock(&d->lock);
    if (d->count == d->cap) {
        if (!gth__deque_grow(ctx, d)) { gth__mutex_unlock(&d->lock); return 0; }
    }
    d->buf[d->bottom] = t;
    d->bottom = (d->bottom + 1) % d->cap;
    d->count++;
    gth__mutex_unlock(&d->lock);
    return 1;
}

static int gth__deque_pop_bottom(gth_deque* d, gth_task** out) {
    int ok;
    ok = 0;
    gth__mutex_lock(&d->lock);
    if (d->count > 0) {
        d->bottom = (d->bottom - 1 + d->cap) % d->cap;
        *out = d->buf[d->bottom];
        d->count--;
        ok = 1;
    }
    gth__mutex_unlock(&d->lock);
    return ok;
}

static int gth__deque_steal_top(gth_deque* d, gth_task** out) {
    int ok;
    ok = 0;
    gth__mutex_lock(&d->lock);
    if (d->count > 0) {
        *out = d->buf[d->top];
        d->top = (d->top + 1) % d->cap;
        d->count--;
        ok = 1;
    }
    gth__mutex_unlock(&d->lock);
    return ok;
}

/* ---------------- Scheduling / Execution ---------------- */

static int gth__tls_index(struct gth_context* ctx) {
    long v;
    if (!ctx->tls_ready) return -1;
    v = (long)pthread_getspecific(ctx->tls_key);
    if (v <= 0) return -1;
    return (int)(v - 1);
}

static int gth__should_stop(struct gth_context* ctx) {
    int s;
    gth__mutex_lock(&ctx->stop_lock);
    s = ctx->stop;
    gth__mutex_unlock(&ctx->stop_lock);
    return s;
}

static void gth__inflight_inc(struct gth_context* ctx) {
    gth__mutex_lock(&ctx->inflight_lock);
    ctx->inflight += 1;
    gth__mutex_unlock(&ctx->inflight_lock);
}

static void gth__inflight_dec(struct gth_context* ctx) {
    gth__mutex_lock(&ctx->inflight_lock);
    ctx->inflight -= 1;
    if (ctx->inflight == 0) gth__cond_broadcast(&ctx->inflight_cond);
    gth__mutex_unlock(&ctx->inflight_lock);
}

static int gth__pick_worker_rr(struct gth_context* ctx) {
    int idx;
    if (ctx->worker_n <= 0) return -1;
    gth__mutex_lock(&ctx->rr_lock);
    idx = ctx->rr;
    ctx->rr += 1;
    if (ctx->rr < 0) ctx->rr = 0;
    gth__mutex_unlock(&ctx->rr_lock);
    return idx % ctx->worker_n;
}

static int gth__enqueue_runnable(struct gth_context* ctx, gth_task* t, int preferred) {
    int ok;

    ok = 0;
    if (ctx->worker_n > 0 && preferred >= 0 && preferred < ctx->worker_n) {
        ok = gth__deque_push_bottom(ctx, &ctx->workers[preferred].dq, t);
        if (!ok) ok = gth__queue_push(ctx, &ctx->global_q, t);
    } else {
        ok = gth__queue_push(ctx, &ctx->global_q, t);
    }

    if (ok) {
        gth__inflight_inc(ctx);
        if (ctx->worker_n > 0) gth__sema_post(&ctx->work_sema);
    }
    return ok;
}

static int gth__enqueue_ready(struct gth_context* ctx, gth_task* t) {
    int self, pref;
    self = gth__tls_index(ctx);
    pref = (self >= 0) ? self : gth__pick_worker_rr(ctx);
    return gth__enqueue_runnable(ctx, t, pref);
}

static int gth__get_work(struct gth_context* ctx, int self, gth_task** out) {
    int i, start;

    /* 1) own deque */
    if (self >= 0 && self < ctx->worker_n) {
        if (gth__deque_pop_bottom(&ctx->workers[self].dq, out)) return 1;
    }

    /* 2) global queue */
    if (gth__queue_pop(&ctx->global_q, out)) return 1;

    /* 3) steal */
    if (ctx->worker_n <= 1) return 0;

    start = (self >= 0) ? (self + 1) : 0;
    for (i = 0; i < ctx->worker_n; i++) {
        int victim;
        victim = (start + i) % ctx->worker_n;
        if (victim == self) continue;
        if (gth__deque_steal_top(&ctx->workers[victim].dq, out)) return 1;
    }
    return 0;
}

static void gth__group_done(gth_group* g) {
    gth__mutex_lock(&g->lock);
    g->count -= 1;
    if (g->count == 0) gth__cond_broadcast(&g->cond);
    gth__mutex_unlock(&g->lock);
}

static void gth__task_maybe_free(struct gth_context* ctx, gth_task* t) {
    int do_free;
    do_free = 0;
    gth__mutex_lock(&t->lock);
    if (t->done && t->refcount == 0) do_free = 1;
    gth__mutex_unlock(&t->lock);
    if (do_free) gth__task_free(ctx, t);
}

static void gth__run_task(struct gth_context* ctx, gth_task* t);

static void gth__prereq_satisfied(struct gth_context* ctx, gth_task* dependent) {
    int should_enqueue;
    should_enqueue = 0;

    gth__mutex_lock(&dependent->lock);
    if (dependent->remaining_prereqs > 0) dependent->remaining_prereqs -= 1;

    if (dependent->remaining_prereqs == 0 &&
        dependent->kicked &&
        dependent->state == GTH_TASK_WAITING &&
        !dependent->done) {
        dependent->state = GTH_TASK_READY;
        should_enqueue = 1;
    }
    gth__mutex_unlock(&dependent->lock);

    if (should_enqueue) {
        if (!gth__enqueue_ready(ctx, dependent)) {
            /* Out of memory: execute inline as a last resort. */
            gth_task_cancel(ctx, dependent);
            gth__inflight_inc(ctx);
            gth__run_task(ctx, dependent);
        }
    }
}

static void gth__finish_task(struct gth_context* ctx, gth_task* t) {
    gth_edge* edges;
    gth_group* g;

    edges = 0;
    g = 0;

    gth__mutex_lock(&t->lock);
    edges = t->out;
    t->out = 0;
    g = t->group;

    t->done = 1;
    t->state = GTH_TASK_DONE;

    gth__cond_broadcast(&t->done_cond);
    gth__mutex_unlock(&t->lock);

    /* schedule dependents */
    while (edges) {
        gth_edge* e;
        gth_task* dep;

        e = edges;
        edges = edges->next;

        dep = e->to;

        gth__prereq_satisfied(ctx, dep);

        gth__edge_free(ctx, e);
    }

    /* group done */
    if (g) gth__group_done(g);

    /* decrement inflight for this runnable */
    gth__inflight_dec(ctx);

    /* maybe free if user released */
    gth__task_maybe_free(ctx, t);
}

static void gth__run_task(struct gth_context* ctx, gth_task* t) {
    int canceled;

    canceled = 0;

    /* mark running */
    gth__mutex_lock(&t->lock);
    if (t->state == GTH_TASK_DONE) {
        gth__mutex_unlock(&t->lock);
        return;
    }
    t->state = GTH_TASK_RUNNING;
    canceled = t->cancel ? 1 : 0;
    gth__mutex_unlock(&t->lock);

    if (!canceled && t->fn) {
        t->fn(t->user);
    } else {
        gth__mutex_lock(&t->lock);
        t->canceled = 1;
        gth__mutex_unlock(&t->lock);
    }

    gth__finish_task(ctx, t);
}

/* ---------------- Worker Thread ---------------- */

typedef struct gth_worker_start {
    gth_context* ctx;
    int index;
} gth_worker_start;

static void* gth__worker_main(void* p) {
    gth_worker_start* s;
    gth_context* ctx;
    int idx;

    s = (gth_worker_start*)p;
    ctx = s->ctx;
    idx = s->index;
    gth__free(ctx, s);

    /* TLS store (index+1) */
    if (ctx->tls_ready) pthread_setspecific(ctx->tls_key, (void*)(long)(idx + 1));

    for (;;) {
        gth_task* t;

        gth__sema_wait(&ctx->work_sema);

        if (gth__should_stop(ctx)) break;

        t = 0;
        if (gth__get_work(ctx, idx, &t)) {
            if (t) gth__run_task(ctx, t);
        }

        if (gth__should_stop(ctx)) break;
    }

    return 0;
}

/* ---------------- Public API ---------------- */

gth_context* gth_create(const gth_config* cfg) {
    gth_context* ctx;
    gth_config c;
    int i;

    c = cfg ? *cfg : gth_config_default();

    /* sanitize */
    if (c.worker_count < 0) c.worker_count = 0;
    if (c.local_queue_initial_cap <= 0) c.local_queue_initial_cap = 256;
    if (c.global_queue_initial_cap <= 0) c.global_queue_initial_cap = 1024;
    if (c.task_block_size <= 0) c.task_block_size = 1024;
    if (c.edge_block_size <= 0) c.edge_block_size = 2048;

    /* Context bootstrap uses system malloc for ctx itself.
       Everything else uses user allocator if provided. */
    ctx = (gth_context*)malloc(sizeof(*ctx));
    if (!ctx) return 0;
    memset(ctx, 0, sizeof(*ctx));

    ctx->cfg = c;
    ctx->malloc_fn = c.malloc_fn;
    ctx->free_fn = c.free_fn;
    ctx->alloc_ud = c.alloc_ud;

    ctx->worker_n = c.worker_count;
    ctx->workers = 0;

    gth__mutex_init(&ctx->stop_lock);
    ctx->stop = 0;

    gth__mutex_init(&ctx->rr_lock);
    ctx->rr = 0;

    gth__mutex_init(&ctx->inflight_lock);
    gth__cond_init(&ctx->inflight_cond);
    ctx->inflight = 0;

    gth__mutex_init(&ctx->pool_lock);
    ctx->free_tasks = 0;
    ctx->free_edges = 0;
    ctx->blocks = 0;

    /* Pre-grow a bit so first submit is fast */
    gth__mutex_lock(&ctx->pool_lock);
    gth__grow_tasks(ctx);
    gth__grow_edges(ctx);
    gth__mutex_unlock(&ctx->pool_lock);

    if (!gth__queue_init(ctx, &ctx->global_q, c.global_queue_initial_cap)) {
        gth_destroy(ctx);
        return 0;
    }

    gth__sema_init(&ctx->work_sema);

    /* TLS key */
    ctx->tls_ready = (pthread_key_create(&ctx->tls_key, 0) == 0) ? 1 : 0;

    /* workers */
    if (ctx->worker_n > 0) {
        ctx->workers = (gth_worker*)gth__alloc(ctx, (size_t)ctx->worker_n * sizeof(gth_worker));
        if (!ctx->workers) { gth_destroy(ctx); return 0; }
        memset(ctx->workers, 0, (size_t)ctx->worker_n * sizeof(gth_worker));

        for (i = 0; i < ctx->worker_n; i++) {
            ctx->workers[i].index = i;
            if (!gth__deque_init(ctx, &ctx->workers[i].dq, c.local_queue_initial_cap)) {
                gth_destroy(ctx);
                return 0;
            }
        }

        for (i = 0; i < ctx->worker_n; i++) {
            gth_worker_start* st;
            st = (gth_worker_start*)gth__alloc(ctx, sizeof(*st));
            if (!st) { gth_destroy(ctx); return 0; }
            st->ctx = ctx;
            st->index = i;

            if (pthread_create(&ctx->workers[i].thread, 0, gth__worker_main, st) != 0) {
                gth__free(ctx, st);
                gth_destroy(ctx);
                return 0;
            }
        }
    } else {
        /* no workers => main must pump, so force help on waits */
        ctx->cfg.enable_main_help = 1;
    }

    return ctx;
}

void gth_destroy(gth_context* ctx) {
    int i;
    gth_block* b;

    if (!ctx) return;

    /* Try to flush runnable tasks before stopping workers */
    gth_wait_idle(ctx);

    /* stop workers */
    gth__mutex_lock(&ctx->stop_lock);
    ctx->stop = 1;
    gth__mutex_unlock(&ctx->stop_lock);

    /* wake all workers */
    if (ctx->worker_n > 0) {
        for (i = 0; i < ctx->worker_n; i++) gth__sema_post(&ctx->work_sema);
        for (i = 0; i < ctx->worker_n; i++) pthread_join(ctx->workers[i].thread, 0);
    }

    /* destroy worker deques */
    if (ctx->workers) {
        for (i = 0; i < ctx->worker_n; i++) gth__deque_destroy(ctx, &ctx->workers[i].dq);
        gth__free(ctx, ctx->workers);
        ctx->workers = 0;
    }

    /* destroy global queue */
    gth__queue_destroy(ctx, &ctx->global_q);

    /* destroy TLS + sema */
    if (ctx->tls_ready) pthread_key_delete(ctx->tls_key);
    gth__sema_destroy(&ctx->work_sema);

    /* sync primitives */
    gth__cond_destroy(&ctx->inflight_cond);
    gth__mutex_destroy(&ctx->inflight_lock);

    gth__mutex_destroy(&ctx->rr_lock);
    gth__mutex_destroy(&ctx->stop_lock);

    /* destroy pooled task mutex/conds cleanly */
    b = ctx->blocks;
    while (b) {
        if (b->kind == GTH_BLOCK_TASKS) {
            int j;
            gth_task* arr;
            arr = (gth_task*)b->mem;
            for (j = 0; j < b->count; j++) {
                gth__cond_destroy(&arr[j].done_cond);
                gth__mutex_destroy(&arr[j].lock);
            }
        }
        b = b->next;
    }

    /* free blocks (task/edge arrays) */
    b = ctx->blocks;
    while (b) {
        gth_block* next;
        next = b->next;
        gth__free(ctx, b->mem);
        gth__free(ctx, b);
        b = next;
    }
    ctx->blocks = 0;

    gth__mutex_destroy(&ctx->pool_lock);

    /* ctx itself allocated with system malloc */
    free(ctx);
}

int gth_worker_count(gth_context* ctx) {
    if (!ctx) return 0;
    return ctx->worker_n;
}

/* ---------------- Task API ---------------- */

gth_task* gth_task_create(gth_context* ctx, gth_task_fn fn, void* user) {
    gth_task* t;
    if (!ctx || !fn) return 0;
    t = gth__task_alloc(ctx);
    if (!t) return 0;

    gth__mutex_lock(&t->lock);
    t->fn = fn;
    t->user = user;
    gth__mutex_unlock(&t->lock);

    return t;
}

void gth_task_retain(gth_context* ctx, gth_task* t) {
    (void)ctx;
    if (!t) return;
    gth__mutex_lock(&t->lock);
    t->refcount += 1;
    gth__mutex_unlock(&t->lock);
}

void gth_task_release(gth_context* ctx, gth_task* t) {
    int do_free;
    do_free = 0;
    if (!ctx || !t) return;

    gth__mutex_lock(&t->lock);
    t->refcount -= 1;
    if (t->refcount < 0) t->refcount = 0;
    if (t->done && t->refcount == 0) do_free = 1;
    gth__mutex_unlock(&t->lock);

    if (do_free) gth__task_free(ctx, t);
}

void gth_task_cancel(gth_context* ctx, gth_task* t) {
    (void)ctx;
    if (!t) return;
    gth__mutex_lock(&t->lock);
    t->cancel = 1;
    gth__mutex_unlock(&t->lock);
}

int gth_task_is_done(gth_context* ctx, gth_task* t) {
    int d;
    (void)ctx;
    if (!t) return 1;
    gth__mutex_lock(&t->lock);
    d = t->done;
    gth__mutex_unlock(&t->lock);
    return d;
}

int gth_task_is_canceled(gth_context* ctx, gth_task* t) {
    int c;
    (void)ctx;
    if (!t) return 0;
    gth__mutex_lock(&t->lock);
    c = t->canceled;
    gth__mutex_unlock(&t->lock);
    return c;
}

int gth_task_add_prereq(gth_context* ctx, gth_task* task, gth_task* prereq) {
    int prereq_done;
    gth_edge* e;

    if (!ctx || !task || !prereq) return 0;
    if (task == prereq) return 0;

    prereq_done = 0;
    e = 0;

    /* Lock prereq first to avoid race with its completion. */
    gth__mutex_lock(&prereq->lock);
    prereq_done = prereq->done ? 1 : 0;
    if (!prereq_done) {
        /* task must not be kicked yet */
        gth__mutex_lock(&task->lock);
        if (task->kicked) {
            gth__mutex_unlock(&task->lock);
            gth__mutex_unlock(&prereq->lock);
            return 0;
        }
        task->remaining_prereqs += 1;
        gth__mutex_unlock(&task->lock);

        e = gth__edge_alloc(ctx);
        if (!e) {
            /* roll back prereq count increment */
            gth__mutex_lock(&task->lock);
            task->remaining_prereqs -= 1;
            if (task->remaining_prereqs < 0) task->remaining_prereqs = 0;
            gth__mutex_unlock(&task->lock);

            gth__mutex_unlock(&prereq->lock);
            return 0;
        }
        e->to = task;
        e->next = prereq->out;
        prereq->out = e;
    }
    gth__mutex_unlock(&prereq->lock);

    return 1;
}

int gth_task_kick(gth_context* ctx, gth_task* task) {
    int should_enqueue;
    int ok;

    if (!ctx || !task) return 0;

    should_enqueue = 0;
    ok = 1;

    gth__mutex_lock(&task->lock);
    if (task->kicked) {
        gth__mutex_unlock(&task->lock);
        return 1;
    }
    task->kicked = 1;

    if (task->remaining_prereqs == 0) {
        task->state = GTH_TASK_READY;
        should_enqueue = 1;
    } else {
        task->state = GTH_TASK_WAITING;
    }
    gth__mutex_unlock(&task->lock);

    if (should_enqueue) {
        ok = gth__enqueue_ready(ctx, task);
        if (!ok) {
            /* fallback: run inline */
            gth__inflight_inc(ctx);
            gth__run_task(ctx, task);
            ok = 1;
        }
    }
    return ok;
}

gth_task* gth_submit(gth_context* ctx, gth_task_fn fn, void* user) {
    gth_task* t;
    if (!ctx || !fn) return 0;
    t = gth_task_create(ctx, fn, user);
    if (!t) return 0;
    if (!gth_task_kick(ctx, t)) {
        gth_task_release(ctx, t);
        return 0;
    }
    return t;
}

gth_task* gth_then(gth_context* ctx, gth_task* after, gth_task_fn fn, void* user) {
    gth_task* t;
    int after_done;

    if (!ctx || !after || !fn) return 0;

    t = gth_task_create(ctx, fn, user);
    if (!t) return 0;

    /* Kick is implicit for continuation */
    gth__mutex_lock(&t->lock);
    t->kicked = 1;
    t->state = GTH_TASK_WAITING;
    t->remaining_prereqs = 1;
    gth__mutex_unlock(&t->lock);

    /* Attach as dependent of 'after' */
    gth__mutex_lock(&after->lock);
    after_done = after->done ? 1 : 0;
    if (!after_done) {
        gth_edge* e;
        e = gth__edge_alloc(ctx);
        if (!e) {
            gth__mutex_unlock(&after->lock);
            /* fallback: schedule immediately (no dependency) */
            gth__mutex_lock(&t->lock);
            t->remaining_prereqs = 0;
            t->state = GTH_TASK_READY;
            gth__mutex_unlock(&t->lock);
            if (!gth__enqueue_ready(ctx, t)) {
                gth__inflight_inc(ctx);
                gth__run_task(ctx, t);
            }
            return t;
        }
        e->to = t;
        e->next = after->out;
        after->out = e;
        gth__mutex_unlock(&after->lock);
        return t;
    }
    gth__mutex_unlock(&after->lock);

    /* 'after' already done => satisfy prereq now and schedule */
    gth__mutex_lock(&t->lock);
    t->remaining_prereqs = 0;
    t->state = GTH_TASK_READY;
    gth__mutex_unlock(&t->lock);

    if (!gth__enqueue_ready(ctx, t)) {
        gth__inflight_inc(ctx);
        gth__run_task(ctx, t);
    }

    return t;
}

void gth_task_wait(gth_context* ctx, gth_task* t) {
    int done;

    if (!ctx || !t) return;

    for (;;) {
        if (ctx->cfg.enable_main_help) {
            gth_pump(ctx, 64);
        }

        gth__mutex_lock(&t->lock);
        done = t->done;
        if (!done && ctx->worker_n > 0) {
            gth__cond_wait(&t->done_cond, &t->lock);
        }
        done = t->done;
        gth__mutex_unlock(&t->lock);

        if (done) break;

        if (ctx->worker_n == 0) continue;
    }
}

/* ---------------- Groups ---------------- */

gth_group* gth_group_create(gth_context* ctx) {
    gth_group* g;
    if (!ctx) return 0;
    g = (gth_group*)gth__alloc(ctx, sizeof(*g));
    if (!g) return 0;
    memset(g, 0, sizeof(*g));
    gth__mutex_init(&g->lock);
    gth__cond_init(&g->cond);
    g->count = 0;
    return g;
}

void gth_group_destroy(gth_context* ctx, gth_group* g) {
    if (!ctx || !g) return;
    gth__cond_destroy(&g->cond);
    gth__mutex_destroy(&g->lock);
    gth__free(ctx, g);
}

void gth_group_add(gth_context* ctx, gth_group* g, int delta) {
    (void)ctx;
    if (!g) return;
    gth__mutex_lock(&g->lock);
    g->count += delta;
    if (g->count == 0) gth__cond_broadcast(&g->cond);
    gth__mutex_unlock(&g->lock);
}

void gth_group_done(gth_context* ctx, gth_group* g) {
    (void)ctx;
    if (!g) return;
    gth__group_done(g);
}

void gth_group_wait(gth_context* ctx, gth_group* g) {
    int c;

    if (!ctx || !g) return;

    for (;;) {
        if (ctx->cfg.enable_main_help) gth_pump(ctx, 64);

        gth__mutex_lock(&g->lock);
        c = g->count;
        if (c > 0 && ctx->worker_n > 0) {
            gth__cond_wait(&g->cond, &g->lock);
        }
        c = g->count;
        gth__mutex_unlock(&g->lock);

        if (c == 0) break;
        if (ctx->worker_n == 0) continue;
    }
}

void gth_group_submit(gth_context* ctx, gth_group* g, gth_task_fn fn, void* user) {
    gth_task* t;
    if (!ctx || !g || !fn) return;

    gth_group_add(ctx, g, 1);

    t = gth_task_create(ctx, fn, user);
    if (!t) {
        gth_group_done(ctx, g);
        return;
    }

    /* bind group */
    gth__mutex_lock(&t->lock);
    t->group = g;
    gth__mutex_unlock(&t->lock);

    /* kick and detach handle */
    gth_task_kick(ctx, t);
    gth_task_release(ctx, t);
}

/* ---------------- Parallel For ---------------- */

typedef struct gth_pf_payload {
    gth_range_fn fn;
    gth_range r;
    gth_context* ctx;
} gth_pf_payload;

static void gth__pf_job(void* p) {
    gth_pf_payload* b;
    b = (gth_pf_payload*)p;
    b->fn(&b->r);
    gth__free(b->ctx, b);
}

void gth_parallel_for(gth_context* ctx, gth_group* g_or_null,
                      int count, int chunk,
                      gth_range_fn fn, void* user) {
    gth_group* g;
    int i;
    int created_group;

    if (!ctx || !fn) return;
    if (count <= 0) return;
    if (chunk <= 0) chunk = 64;

    g = g_or_null;
    created_group = 0;
    if (!g) {
        g = gth_group_create(ctx);
        if (!g) return;
        created_group = 1;
    }

    for (i = 0; i < count; i += chunk) {
        int start, end;
        gth_pf_payload* b;

        start = i;
        end = i + chunk;
        if (end > count) end = count;

        b = (gth_pf_payload*)gth__alloc(ctx, sizeof(*b));
        if (!b) break;
        b->fn = fn;
        b->r.start = start;
        b->r.end = end;
        b->r.user = user;
        b->ctx = ctx;

        gth_group_submit(ctx, g, gth__pf_job, b);
    }

    if (created_group) {
        gth_group_wait(ctx, g);
        gth_group_destroy(ctx, g);
    }
}

/* ---------------- Pump / Idle ---------------- */

int gth_pump(gth_context* ctx, int max_tasks) {
    int executed;
    executed = 0;
    if (!ctx) return 0;

    for (;;) {
        gth_task* t;
        int reserved;

        if (max_tasks > 0 && executed >= max_tasks) break;

        reserved = 0;
        if (ctx->worker_n > 0) {
            reserved = gth__sema_trywait(&ctx->work_sema);
            if (!reserved) break;
        }

        t = 0;
        if (gth__get_work(ctx, -1, &t) && t) {
            gth__run_task(ctx, t);
            executed += 1;
        } else {
            if (ctx->worker_n > 0 && reserved) gth__sema_post(&ctx->work_sema);
            break;
        }
    }

    return executed;
}

void gth_wait_idle(gth_context* ctx) {
    int in;

    if (!ctx) return;

    for (;;) {
        if (ctx->cfg.enable_main_help) {
            gth_pump(ctx, 128);
        }

        if (ctx->worker_n == 0) {
            gth__mutex_lock(&ctx->inflight_lock);
            in = ctx->inflight;
            gth__mutex_unlock(&ctx->inflight_lock);
            if (in == 0) break;
            continue;
        }

        gth__mutex_lock(&ctx->inflight_lock);
        in = ctx->inflight;
        if (in == 0) {
            gth__mutex_unlock(&ctx->inflight_lock);
            break;
        }
        gth__cond_wait(&ctx->inflight_cond, &ctx->inflight_lock);
        gth__mutex_unlock(&ctx->inflight_lock);
    }
}
