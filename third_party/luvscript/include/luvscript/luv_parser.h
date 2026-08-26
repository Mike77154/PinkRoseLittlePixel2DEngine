#ifndef LUV_PARSER_H
#define LUV_PARSER_H

#include "luv_program.h"
#include "luv_lexer.h"

LUV_BEGIN_DECLS

typedef struct luv_context {
  luv_arena arena;
  luv_diag diag;
} luv_context;

LUV_API void luv_init(luv_context* ctx, void* mem, luv_size bytes);
LUV_API luv_result luv_parse(luv_context* ctx, const char* src, luv_size src_len, luv_program** out_prog);

LUV_END_DECLS

#endif
