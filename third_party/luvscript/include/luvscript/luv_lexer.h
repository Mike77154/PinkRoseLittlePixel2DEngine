#ifndef LUV_LEXER_H
#define LUV_LEXER_H

#include "luv_token.h"

LUV_BEGIN_DECLS

typedef struct luv_lexer {
  const char* src;
  luv_size len;
  luv_size i;
  luv_u32 line;
  luv_u32 col;
  luv_diag* diag;
} luv_lexer;

LUV_API void luv_lexer_init(luv_lexer* lx, const char* src, luv_size len, luv_diag* diag);
LUV_API luv_token luv_lexer_next(luv_lexer* lx);
LUV_API luv_token luv_lexer_peek_token(luv_lexer* lx);

LUV_END_DECLS

#endif
