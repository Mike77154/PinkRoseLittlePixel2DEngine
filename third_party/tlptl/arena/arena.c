#include "arena.h"

#include <string.h>

static size_t gk_align_up(size_t value, size_t align)
{
    size_t mask;
    if (align <= 1)
    {
        return value;
    }
    mask = align - 1;
    return (value + mask) & ~mask;
}

void gk_arena_init(GK_Arena *arena, void *memory, size_t capacity)
{
    arena->base = (unsigned char *)memory;
    arena->capacity = capacity;
    arena->offset = 0;
}

void gk_arena_reset(GK_Arena *arena)
{
    arena->offset = 0;
}

void *gk_arena_alloc(GK_Arena *arena, size_t size, size_t align)
{
    size_t start;
    if (!arena)
    {
        return 0;
    }
    start = gk_align_up(arena->offset, align);
    if (start + size > arena->capacity)
    {
        return 0;
    }
    arena->offset = start + size;
    return arena->base + start;
}

char *gk_arena_strdup(GK_Arena *arena, const char *text)
{
    size_t len;
    char *copy;
    if (!text)
    {
        return 0;
    }
    len = strlen(text);
    copy = (char *)gk_arena_alloc(arena, len + 1, 1);
    if (!copy)
    {
        return 0;
    }
    memcpy(copy, text, len + 1);
    return copy;
}

char *gk_arena_strndup(GK_Arena *arena, const char *text, size_t len)
{
    char *copy;
    copy = (char *)gk_arena_alloc(arena, len + 1, 1);
    if (!copy)
    {
        return 0;
    }
    memcpy(copy, text, len);
    copy[len] = '\0';
    return copy;
}
