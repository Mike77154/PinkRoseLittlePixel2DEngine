#include "luvscript/luv_arena.h"

LUV_API void luv_arena_init(luv_arena* a, void* mem, luv_size bytes) {
  if (a == LUV_NULL) return;
  a->base = (luv_u8*)mem;
  a->cap = bytes;
  a->off = 0;
}

LUV_API void luv_arena_reset(luv_arena* a) {
  if (a != LUV_NULL) a->off = 0;
}

LUV_API luv_size luv_arena_mark(const luv_arena* a) {
  if (a == LUV_NULL) return 0;
  return a->off;
}

LUV_API void luv_arena_rewind(luv_arena* a, luv_size mark) {
  if (a == LUV_NULL) return;
  if (mark <= a->cap) a->off = mark;
}

LUV_API void* luv_arena_alloc(luv_arena* a, luv_size size, luv_size align) {
  luv_size pos;
  luv_size next;
  if (a == LUV_NULL || a->base == LUV_NULL) return LUV_NULL;
  if (size == 0) size = 1;
  pos = luv_align_forward(a->off, align);
  next = pos + size;
  if (next < pos || next > a->cap) return LUV_NULL;
  a->off = next;
  return (void*)(a->base + pos);
}

LUV_API void* luv_arena_alloc_zero(luv_arena* a, luv_size size, luv_size align) {
  void* p;
  p = luv_arena_alloc(a, size, align);
  if (p != LUV_NULL) luv_memzero(p, size);
  return p;
}

LUV_API luv_str luv_arena_copy_str(luv_arena* a, luv_str s) {
  char* p;
  luv_str out;
  out.ptr = LUV_NULL;
  out.len = 0;
  p = (char*)luv_arena_alloc(a, s.len + 1, 1);
  if (p == LUV_NULL) return out;
  if (s.len > 0) luv_memcpy(p, s.ptr, s.len);
  p[s.len] = '\0';
  out.ptr = p;
  out.len = s.len;
  return out;
}

LUV_API luv_str luv_arena_copy_str_lower(luv_arena* a, luv_str s) {
  char* p;
  luv_size i;
  luv_str out;
  out.ptr = LUV_NULL;
  out.len = 0;
  p = (char*)luv_arena_alloc(a, s.len + 1, 1);
  if (p == LUV_NULL) return out;
  for (i = 0; i < s.len; i++) p[i] = (char)luv_ascii_lower((luv_u8)s.ptr[i]);
  p[s.len] = '\0';
  out.ptr = p;
  out.len = s.len;
  return out;
}
