#include "vngn_arena.h"

void vngn_arena_init(VngnArena *arena, void *memory, long capacity)
{
    arena->base = (unsigned char *)memory;
    arena->capacity = capacity;
    arena->used = 0L;
}

void vngn_arena_reset(VngnArena *arena)
{
    arena->used = 0L;
}

void *vngn_arena_alloc(VngnArena *arena, long size)
{
    long aligned;
    void *ptr;

    if (size < 0L) {
        return NULL;
    }

    aligned = (size + 7L) & ~7L;
    if (arena->used + aligned > arena->capacity) {
        return NULL;
    }

    ptr = arena->base + arena->used;
    arena->used += aligned;
    return ptr;
}

char *vngn_arena_strdup_n(VngnArena *arena, const char *text, int len)
{
    char *dst;
    int i;

    if (len < 0) {
        return NULL;
    }

    dst = (char *)vngn_arena_alloc(arena, (long)len + 1L);
    if (dst == NULL) {
        return NULL;
    }

    for (i = 0; i < len; ++i) {
        dst[i] = text[i];
    }
    dst[len] = '\0';
    return dst;
}

char *vngn_arena_strdup(VngnArena *arena, const char *text)
{
    int len;

    if (text == NULL) {
        return NULL;
    }

    len = (int)strlen(text);
    return vngn_arena_strdup_n(arena, text, len);
}
