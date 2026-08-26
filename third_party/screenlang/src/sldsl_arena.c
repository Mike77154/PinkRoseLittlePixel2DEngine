#include "sldsl_internal.h"

void sldsl_arena_init(SlDslArena *arena, unsigned char *buffer, int capacity)
{
    if (arena == 0) return;
    arena->base = buffer;
    arena->capacity = capacity;
    arena->used = 0;
    arena->peak = 0;
}

void sldsl_arena_reset(SlDslArena *arena)
{
    if (arena == 0) return;
    arena->used = 0;
}

void *sldsl_arena_push(SlDslArena *arena, int size, int align)
{
    int mask;
    int pos;
    int pad;
    unsigned char *ptr;
    if (arena == 0 || arena->base == 0 || size <= 0) return 0;
    if (align <= 0) align = 1;
    mask = align - 1;
    pos = arena->used;
    pad = 0;
    if ((align & mask) == 0) {
        pad = (align - (pos & mask)) & mask;
    } else {
        while (((pos + pad) % align) != 0) ++pad;
    }
    if (arena->used + pad + size > arena->capacity) return 0;
    arena->used += pad;
    ptr = arena->base + arena->used;
    arena->used += size;
    if (arena->used > arena->peak) arena->peak = arena->used;
    sldsl_zero(ptr, size);
    return (void *)ptr;
}
