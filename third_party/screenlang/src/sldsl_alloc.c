#include "sldsl_internal.h"

void sldsl_alloc_init(SlDslAlloc *alloc, SlDslArena *arena)
{
    if (alloc == 0) return;
    alloc->arena = arena;
    alloc->last_status = SLDSL_OK;
}

void *sldsl_alloc_take(SlDslAlloc *alloc, int size, int align)
{
    void *ptr;
    if (alloc == 0) return 0;
    ptr = sldsl_arena_push(alloc->arena, size, align);
    alloc->last_status = ptr != 0 ? SLDSL_OK : SLDSL_ERR_CAPACITY;
    return ptr;
}
