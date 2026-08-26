#include "arena.h"

#include <string.h>

void arena_init(Arena *arena)
{
    arena->offset = 0u;
}

void *arena_alloc(Arena *arena, size_t size, size_t align)
{
    size_t cursor;
    size_t mask;

    if (align == 0u) {
        align = 1u;
    }

    cursor = arena->offset;
    mask = align - 1u;
    if ((cursor & mask) != 0u) {
        cursor = (cursor + mask) & ~mask;
    }

    if (cursor + size > (size_t)CPL_ARENA_CAPACITY) {
        return (void *)0;
    }

    arena->offset = cursor + size;
    return (void *)(arena->data + cursor);
}

char *arena_strdup_n(Arena *arena, const char *text, size_t length)
{
    char *copy;

    copy = (char *)arena_alloc(arena, length + 1u, 1u);
    if (copy == (char *)0) {
        return (char *)0;
    }

    if (length > 0u) {
        memcpy(copy, text, length);
    }
    copy[length] = '\0';
    return copy;
}

char *arena_strdup(Arena *arena, const char *text)
{
    return arena_strdup_n(arena, text, strlen(text));
}
