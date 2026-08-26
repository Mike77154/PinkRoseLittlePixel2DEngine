#include "nakama_camera_dsl/nakama_camera_dsl.h"

void *nkd_alloc_bytes(nkd_arena *arena, int byte_count)
{
    return nkd_arena_push(arena, byte_count);
}

void nkd_alloc_rewind(nkd_arena *arena, int mark)
{
    if (arena == 0) {
        return;
    }
    if (mark < 0) {
        mark = 0;
    }
    if (mark > arena->used) {
        return;
    }
    arena->used = mark;
}

int nkd_alloc_mark(const nkd_arena *arena)
{
    if (arena == 0) {
        return 0;
    }
    return arena->used;
}
