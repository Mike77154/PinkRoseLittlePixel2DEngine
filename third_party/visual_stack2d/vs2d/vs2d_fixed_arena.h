#ifndef VS2D_FIXED_ARENA_H
#define VS2D_FIXED_ARENA_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>

typedef struct VS2D_Arena {
    unsigned char *base;
    unsigned long capacity;
    unsigned long offset;
    void *last_ptr;
} VS2D_Arena;

void vs2d_arena_init(VS2D_Arena *arena, void *memory, unsigned long capacity);
void vs2d_arena_reset(VS2D_Arena *arena);
unsigned long vs2d_arena_bytes_used(const VS2D_Arena *arena);
void *vs2d_arena_alloc_aligned(VS2D_Arena *arena, unsigned long size, unsigned long alignment);
void *vs2d_arena_alloc_adapter(void *user, size_t size);
void *vs2d_arena_realloc_adapter(void *user, void *ptr, size_t size);
void vs2d_arena_free_adapter(void *user, void *ptr);

#ifdef __cplusplus
}
#endif

#endif
