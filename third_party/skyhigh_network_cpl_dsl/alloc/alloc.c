#include "alloc.h"

void *alloc_from_arena(Arena *arena, size_t size, size_t align)
{
    return arena_alloc(arena, size, align);
}
