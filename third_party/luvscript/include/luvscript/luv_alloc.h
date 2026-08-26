#ifndef LUV_ALLOC_H
#define LUV_ALLOC_H

#include "luv_arena.h"

LUV_BEGIN_DECLS

typedef struct luv_allocator {
  luv_arena* arena;
  luv_size bytes_used;
  luv_size bytes_limit;
} luv_allocator;

LUV_API void luv_alloc_init(luv_allocator* al, luv_arena* arena, luv_size limit_bytes);
LUV_API void* luv_alloc_bytes(luv_allocator* al, luv_size size, luv_size align);
LUV_API void* luv_alloc_zero(luv_allocator* al, luv_size size, luv_size align);

LUV_END_DECLS

#endif
