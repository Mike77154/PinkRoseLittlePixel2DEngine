#ifndef GK_ARENA_H
#define GK_ARENA_H

#include "common.h"

typedef struct GK_Arena
{
    unsigned char *base;
    size_t         capacity;
    size_t         offset;
} GK_Arena;

void  gk_arena_init(GK_Arena *arena, void *memory, size_t capacity);
void  gk_arena_reset(GK_Arena *arena);
void *gk_arena_alloc(GK_Arena *arena, size_t size, size_t align);
char *gk_arena_strdup(GK_Arena *arena, const char *text);
char *gk_arena_strndup(GK_Arena *arena, const char *text, size_t len);

#endif
