#ifndef GS_ARENA_H
#define GS_ARENA_H

#include "gs_types.h"

typedef struct GsArena
{
    gs_u8 *mem;
    gs_u32 cap;
    gs_u32 pos;
} GsArena;

static void gs_arena_init(GsArena *a, void *mem, gs_u32 cap)
{
    a->mem = (gs_u8 *)mem;
    a->cap = cap;
    a->pos = 0;
}

static void gs_arena_reset(GsArena *a)
{
    a->pos = 0;
}

static void *gs_arena_alloc(GsArena *a, gs_u32 size, gs_u32 align)
{
    gs_u32 p;
    gs_u32 q;

    p = a->pos;
    q = (gs_u32)GS_ALIGN_UP(p, align);

    if (q + size > a->cap)
        return 0;

    a->pos = q + size;
    return (void *)(a->mem + q);
}

#endif
