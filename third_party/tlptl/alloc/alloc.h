#ifndef GK_ALLOC_H
#define GK_ALLOC_H

#include "arena.h"

void *gk_alloc_from_arena(GK_Arena *arena, unsigned long size, unsigned long align);

#endif
