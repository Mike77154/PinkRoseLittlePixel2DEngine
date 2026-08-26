#include "luvscript/luv_alloc.h"

LUV_API void luv_alloc_init(luv_allocator* al, luv_arena* arena, luv_size limit_bytes) {
  if (al == LUV_NULL) return;
  al->arena = arena;
  al->bytes_used = 0;
  al->bytes_limit = limit_bytes;
}

LUV_API void* luv_alloc_bytes(luv_allocator* al, luv_size size, luv_size align) {
  void* p;
  if (al == LUV_NULL || al->arena == LUV_NULL) return LUV_NULL;
  if (al->bytes_limit != 0 && al->bytes_used + size > al->bytes_limit) return LUV_NULL;
  p = luv_arena_alloc(al->arena, size, align);
  if (p != LUV_NULL) al->bytes_used += size;
  return p;
}

LUV_API void* luv_alloc_zero(luv_allocator* al, luv_size size, luv_size align) {
  void* p;
  p = luv_alloc_bytes(al, size, align);
  if (p != LUV_NULL) luv_memzero(p, size);
  return p;
}
