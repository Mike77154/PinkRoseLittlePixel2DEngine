#ifndef NKD_ALLOC_H
#define NKD_ALLOC_H

#include "nakama_camera_dsl/nkd_arena.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API void *nkd_alloc_bytes(nkd_arena *arena, int byte_count);
NKD_API void nkd_alloc_rewind(nkd_arena *arena, int mark);
NKD_API int nkd_alloc_mark(const nkd_arena *arena);

#ifdef __cplusplus
}
#endif

#endif
