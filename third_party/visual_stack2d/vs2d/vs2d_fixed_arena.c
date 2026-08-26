#include "vs2d_fixed_arena.h"

#include <string.h>

typedef struct VS2D_ArenaHeader {
    unsigned long size;
    unsigned long start_offset;
} VS2D_ArenaHeader;

static unsigned long vs2d_align_up(unsigned long value, unsigned long alignment)
{
    unsigned long mask;

    if (alignment == 0UL) {
        return value;
    }

    mask = alignment - 1UL;
    return (value + mask) & ~mask;
}

static VS2D_ArenaHeader *vs2d_header_from_ptr(void *ptr)
{
    if (!ptr) {
        return (VS2D_ArenaHeader*)0;
    }
    return ((VS2D_ArenaHeader*)ptr) - 1;
}

void vs2d_arena_init(VS2D_Arena *arena, void *memory, unsigned long capacity)
{
    if (!arena) {
        return;
    }

    arena->base = (unsigned char*)memory;
    arena->capacity = capacity;
    arena->offset = 0UL;
    arena->last_ptr = (void*)0;
}

void vs2d_arena_reset(VS2D_Arena *arena)
{
    if (!arena) {
        return;
    }

    arena->offset = 0UL;
    arena->last_ptr = (void*)0;
}

unsigned long vs2d_arena_bytes_used(const VS2D_Arena *arena)
{
    if (!arena) {
        return 0UL;
    }
    return arena->offset;
}

void *vs2d_arena_alloc_aligned(VS2D_Arena *arena, unsigned long size, unsigned long alignment)
{
    unsigned long start;
    unsigned long header_offset;
    unsigned long end;
    VS2D_ArenaHeader *header;

    if (!arena || !arena->base || arena->capacity == 0UL) {
        return (void*)0;
    }

    if (size == 0UL) {
        size = 1UL;
    }

    if (alignment < (unsigned long)sizeof(void*)) {
        alignment = (unsigned long)sizeof(void*);
    }

    start = arena->offset;
    header_offset = vs2d_align_up(start, alignment);
    end = header_offset + (unsigned long)sizeof(VS2D_ArenaHeader) + size;

    if (end > arena->capacity) {
        return (void*)0;
    }

    header = (VS2D_ArenaHeader*)(arena->base + header_offset);
    header->size = size;
    header->start_offset = header_offset;

    arena->offset = end;
    arena->last_ptr = (void*)(header + 1);

    return (void*)(header + 1);
}

void *vs2d_arena_alloc_adapter(void *user, size_t size)
{
    return vs2d_arena_alloc_aligned((VS2D_Arena*)user,
                                    (unsigned long)size,
                                    (unsigned long)sizeof(void*));
}

void *vs2d_arena_realloc_adapter(void *user, void *ptr, size_t size)
{
    VS2D_Arena *arena;
    VS2D_ArenaHeader *old_header;
    unsigned long new_size;
    unsigned long new_end;
    void *new_ptr;
    unsigned long copy_size;

    arena = (VS2D_Arena*)user;
    new_size = (unsigned long)size;

    if (!ptr) {
        return vs2d_arena_alloc_adapter(user, size);
    }

    if (!arena) {
        return (void*)0;
    }

    if (new_size == 0UL) {
        new_size = 1UL;
    }

    old_header = vs2d_header_from_ptr(ptr);
    if (!old_header) {
        return (void*)0;
    }

    if (ptr == arena->last_ptr) {
        new_end = old_header->start_offset + (unsigned long)sizeof(VS2D_ArenaHeader) + new_size;
        if (new_end <= arena->capacity) {
            old_header->size = new_size;
            arena->offset = new_end;
            return ptr;
        }
    }

    new_ptr = vs2d_arena_alloc_adapter(user, size);
    if (!new_ptr) {
        return (void*)0;
    }

    copy_size = old_header->size;
    if (copy_size > new_size) {
        copy_size = new_size;
    }

    if (copy_size > 0UL) {
        memcpy(new_ptr, ptr, (size_t)copy_size);
    }

    return new_ptr;
}

void vs2d_arena_free_adapter(void *user, void *ptr)
{
    VS2D_Arena *arena;
    VS2D_ArenaHeader *header;

    (void)user;

    if (!ptr) {
        return;
    }

    arena = (VS2D_Arena*)user;
    if (!arena) {
        return;
    }

    if (ptr == arena->last_ptr) {
        header = vs2d_header_from_ptr(ptr);
        if (header) {
            arena->offset = header->start_offset;
            arena->last_ptr = (void*)0;
        }
    }
}
