#include <string.h>
#include "nakama_camera_dsl/nakama_camera_dsl.h"

void nkd_arena_init(nkd_arena *arena)
{
    if (arena == 0) {
        return;
    }
    memset(arena->bytes, 0, sizeof(arena->bytes));
    arena->used = 0;
    arena->high_water = 0;
}

void nkd_arena_reset(nkd_arena *arena)
{
    if (arena == 0) {
        return;
    }
    arena->used = 0;
}

void *nkd_arena_push(nkd_arena *arena, int byte_count)
{
    void *ptr;
    int aligned;
    if (arena == 0 || byte_count <= 0) {
        return 0;
    }
    aligned = (byte_count + 3) & ~3;
    if (arena->used + aligned > NKD_ARENA_BYTES) {
        return 0;
    }
    ptr = (void *) &arena->bytes[arena->used];
    memset(ptr, 0, (unsigned int) aligned);
    arena->used += aligned;
    if (arena->used > arena->high_water) {
        arena->high_water = arena->used;
    }
    return ptr;
}

int nkd_arena_used(const nkd_arena *arena)
{
    if (arena == 0) {
        return 0;
    }
    return arena->used;
}

int nkd_arena_high_water(const nkd_arena *arena)
{
    if (arena == 0) {
        return 0;
    }
    return arena->high_water;
}
