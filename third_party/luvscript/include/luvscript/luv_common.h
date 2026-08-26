#ifndef LUV_COMMON_H
#define LUV_COMMON_H

#include "luv_config.h"

LUV_BEGIN_DECLS

typedef LUV_INT luv_int;
typedef LUV_SIZE luv_size;
typedef LUV_U32 luv_u32;
typedef LUV_I32 luv_i32;
typedef LUV_U16 luv_u16;
typedef LUV_U8 luv_u8;
typedef int luv_bool;
typedef long luv_fixed;

typedef struct luv_str {
  const char* ptr;
  luv_size len;
} luv_str;

typedef struct luv_span {
  luv_u32 offset;
  luv_u32 line;
  luv_u32 col;
} luv_span;

typedef enum luv_result {
  LUV_OK = 0,
  LUV_ERR_OOM,
  LUV_ERR_LEX,
  LUV_ERR_PARSE,
  LUV_ERR_RUNTIME,
  LUV_ERR_NOT_FOUND,
  LUV_ERR_BAD_TYPE,
  LUV_ERR_OVERFLOW,
  LUV_ERR_UNSUPPORTED,
  LUV_ERR_LIMIT
} luv_result;

typedef struct luv_diag {
  luv_result code;
  luv_span span;
  luv_str detail;
} luv_diag;

LUV_API luv_size luv_strlen(const char* s);
LUV_API void luv_memcpy(void* dst, const void* src, luv_size n);
LUV_API void luv_memzero(void* dst, luv_size n);
LUV_API luv_bool luv_memeq(const void* a, const void* b, luv_size n);
LUV_API luv_str luv_str_make(const char* ptr, luv_size len);
LUV_API luv_str luv_str_lit(const char* s);
LUV_API luv_bool luv_str_eq(luv_str a, luv_str b);
LUV_API luv_bool luv_str_eq_c(luv_str a, const char* b);
LUV_API luv_bool luv_str_eq_ci(luv_str a, const char* b);
LUV_API luv_u32 luv_hash_fnv1a(luv_str s);
LUV_API luv_u8 luv_ascii_lower(luv_u8 c);
LUV_API luv_bool luv_ascii_is_space(luv_u8 c);
LUV_API luv_bool luv_ascii_is_nl(luv_u8 c);
LUV_API luv_bool luv_ascii_is_alpha(luv_u8 c);
LUV_API luv_bool luv_ascii_is_digit(luv_u8 c);
LUV_API luv_bool luv_ascii_is_alnum(luv_u8 c);
LUV_API luv_size luv_align_forward(luv_size value, luv_size align);
LUV_API luv_result luv_write_cstr(luv_result (*write)(void*, const char*, luv_size), void* user, const char* s);

LUV_END_DECLS

#endif
