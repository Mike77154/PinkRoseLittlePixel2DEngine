#ifndef NKD_ARENA_H
#define NKD_ARENA_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API void nkd_arena_init(nkd_arena *arena);
NKD_API void nkd_arena_reset(nkd_arena *arena);
NKD_API void *nkd_arena_push(nkd_arena *arena, int byte_count);
NKD_API int nkd_arena_used(const nkd_arena *arena);
NKD_API int nkd_arena_high_water(const nkd_arena *arena);

#ifdef __cplusplus
}
#endif

#endif
