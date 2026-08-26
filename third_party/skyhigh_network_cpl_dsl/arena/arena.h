#ifndef CPL_ARENA_H
#define CPL_ARENA_H

#include <stddef.h>

#define CPL_ARENA_CAPACITY (256u * 1024u)

typedef struct Arena {
    unsigned char data[CPL_ARENA_CAPACITY];
    size_t offset;
} Arena;

void arena_init(Arena *arena);
void *arena_alloc(Arena *arena, size_t size, size_t align);
char *arena_strdup(Arena *arena, const char *text);
char *arena_strdup_n(Arena *arena, const char *text, size_t length);

#endif
