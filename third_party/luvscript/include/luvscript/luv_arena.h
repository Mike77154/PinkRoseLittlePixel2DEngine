#ifndef LUV_ARENA_H
#define LUV_ARENA_H

#include "luv_common.h"

LUV_BEGIN_DECLS

typedef struct luv_arena {
  luv_u8* base;
  luv_size cap;
  luv_size off;
} luv_arena;

LUV_API void luv_arena_init(luv_arena* a, void* mem, luv_size bytes);
LUV_API void luv_arena_reset(luv_arena* a);
LUV_API luv_size luv_arena_mark(const luv_arena* a);
LUV_API void luv_arena_rewind(luv_arena* a, luv_size mark);
LUV_API void* luv_arena_alloc(luv_arena* a, luv_size size, luv_size align);
LUV_API void* luv_arena_alloc_zero(luv_arena* a, luv_size size, luv_size align);
LUV_API luv_str luv_arena_copy_str(luv_arena* a, luv_str s);
LUV_API luv_str luv_arena_copy_str_lower(luv_arena* a, luv_str s);

LUV_END_DECLS

#endif
