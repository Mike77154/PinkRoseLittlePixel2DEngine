#ifndef CPL_ALLOC_H
#define CPL_ALLOC_H

#include <stddef.h>

#include "arena.h"

void *alloc_from_arena(Arena *arena, size_t size, size_t align);

#endif
