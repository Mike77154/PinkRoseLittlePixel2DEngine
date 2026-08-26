#ifndef VNGN_ARENA_H
#define VNGN_ARENA_H

#include "vngn_common.h"

typedef struct VngnArena {
    unsigned char *base;
    long capacity;
    long used;
} VngnArena;

void vngn_arena_init(VngnArena *arena, void *memory, long capacity);
void vngn_arena_reset(VngnArena *arena);
void *vngn_arena_alloc(VngnArena *arena, long size);
char *vngn_arena_strdup_n(VngnArena *arena, const char *text, int len);
char *vngn_arena_strdup(VngnArena *arena, const char *text);

#endif
