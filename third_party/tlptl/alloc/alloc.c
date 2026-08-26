#include "alloc.h"

void *gk_alloc_from_arena(GK_Arena *arena, unsigned long size, unsigned long align)
{
    return gk_arena_alloc(arena, (size_t)size, (size_t)align);
}
