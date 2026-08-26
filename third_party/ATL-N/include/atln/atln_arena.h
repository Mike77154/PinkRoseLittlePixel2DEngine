#ifndef ATLN_ARENA_H
#define ATLN_ARENA_H

#include "atln_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_Arena {
    unsigned char *base;
    size_t capacity;
    size_t used;
} ATLN_Arena;

void atln_arena_init(ATLN_Arena *arena, void *memory, size_t capacity);
void atln_arena_reset(ATLN_Arena *arena);
size_t atln_arena_mark(const ATLN_Arena *arena);
void atln_arena_pop(ATLN_Arena *arena, size_t mark);
void *atln_arena_alloc(ATLN_Arena *arena, size_t size, size_t alignment);
void *atln_arena_alloc_zero(ATLN_Arena *arena, size_t size, size_t alignment);
char *atln_arena_span_copy0(ATLN_Arena *arena, ATLN_Span text);
char *atln_arena_cstr_copy(ATLN_Arena *arena, const char *text);

#ifdef __cplusplus
}
#endif

#endif
