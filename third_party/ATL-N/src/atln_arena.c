#include "atln/atln_arena.h"

static void atln_zero_memory(unsigned char *p, size_t n)
{
    size_t i;
    if (p == 0) {
        return;
    }
    i = 0U;
    while (i < n) {
        p[i] = 0U;
        i = i + 1U;
    }
}

void atln_arena_init(ATLN_Arena *arena, void *memory, size_t capacity)
{
    if (arena == 0) {
        return;
    }
    arena->base = (unsigned char *) memory;
    arena->capacity = capacity;
    arena->used = 0U;
}

void atln_arena_reset(ATLN_Arena *arena)
{
    if (arena == 0) {
        return;
    }
    arena->used = 0U;
}

size_t atln_arena_mark(const ATLN_Arena *arena)
{
    if (arena == 0) {
        return 0U;
    }
    return arena->used;
}

void atln_arena_pop(ATLN_Arena *arena, size_t mark)
{
    if (arena == 0) {
        return;
    }
    if (mark <= arena->used) {
        arena->used = mark;
    }
}

void *atln_arena_alloc(ATLN_Arena *arena, size_t size, size_t alignment)
{
    size_t mask;
    size_t offset;
    if (arena == 0 || arena->base == 0 || alignment == 0U) {
        return 0;
    }
    mask = alignment - 1U;
    offset = (arena->used + mask) & ~mask;
    if (offset > arena->capacity || size > arena->capacity - offset) {
        return 0;
    }
    arena->used = offset + size;
    return (void *) (arena->base + offset);
}

void *atln_arena_alloc_zero(ATLN_Arena *arena, size_t size, size_t alignment)
{
    void *p;
    p = atln_arena_alloc(arena, size, alignment);
    if (p != 0) {
        atln_zero_memory((unsigned char *) p, size);
    }
    return p;
}

char *atln_arena_span_copy0(ATLN_Arena *arena, ATLN_Span text)
{
    char *dst;
    int i;
    if (text.len < 0) {
        return 0;
    }
    dst = (char *) atln_arena_alloc(arena, (size_t) text.len + 1U, 1U);
    if (dst == 0) {
        return 0;
    }
    i = 0;
    while (i < text.len) {
        dst[i] = text.ptr[i];
        i = i + 1;
    }
    dst[text.len] = '\0';
    return dst;
}

char *atln_arena_cstr_copy(ATLN_Arena *arena, const char *text)
{
    ATLN_Span s;
    s.ptr = text;
    s.len = atln_cstr_len(text);
    return atln_arena_span_copy0(arena, s);
}
