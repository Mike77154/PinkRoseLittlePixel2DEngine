#ifndef LUV_TOKEN_H
#define LUV_TOKEN_H

#include "luv_value.h"

LUV_BEGIN_DECLS

typedef enum luv_tok_kind {
  LUV_TOK_EOF = 0,
  LUV_TOK_NEWLINE,
  LUV_TOK_IDENT,
  LUV_TOK_NUMBER,
  LUV_TOK_FIXED,
  LUV_TOK_STRING,
  LUV_TOK_LPAREN,
  LUV_TOK_RPAREN,
  LUV_TOK_COMMA,
  LUV_TOK_DOT,
  LUV_TOK_COLON,
  LUV_TOK_EQ,
  LUV_TOK_EQEQ,
  LUV_TOK_NEQ,
  LUV_TOK_LT,
  LUV_TOK_LTE,
  LUV_TOK_GT,
  LUV_TOK_GTE,
  LUV_TOK_PLUS,
  LUV_TOK_MINUS,
  LUV_TOK_STAR,
  LUV_TOK_SLASH,
  LUV_KW_WHEN = 100,
  LUV_KW_ELSE,
  LUV_KW_END,
  LUV_KW_SET,
  LUV_KW_REMEMBER,
  LUV_KW_ADD,
  LUV_KW_SUBTRACT,
  LUV_KW_INCREASE,
  LUV_KW_DECREASE,
  LUV_KW_INPUT,
  LUV_KW_DO,
  LUV_KW_FUNCTION,
  LUV_KW_USE,
  LUV_KW_CREATE,
  LUV_KW_DESTROY,
  LUV_KW_SHOW,
  LUV_KW_HIDE,
  LUV_KW_SCREEN,
  LUV_KW_GO,
  LUV_KW_TO,
  LUV_KW_FROM,
  LUV_KW_WHILE,
  LUV_KW_REPEAT,
  LUV_KW_FOR,
  LUV_KW_EACH,
  LUV_KW_IN,
  LUV_KW_AS,
  LUV_KW_RETURN,
  LUV_KW_NOT,
  LUV_KW_AND,
  LUV_KW_OR,
  LUV_KW_BY,
  LUV_KW_TRUE,
  LUV_KW_FALSE
} luv_tok_kind;

typedef struct luv_token {
  luv_tok_kind kind;
  luv_span span;
  luv_str lexeme;
  luv_int int_value;
  luv_fixed fixed_value;
} luv_token;

LUV_API const char* luv_token_name(luv_tok_kind kind);
LUV_API luv_tok_kind luv_keyword_kind(luv_str s);
LUV_API luv_bool luv_token_is_keyword(luv_tok_kind kind);

LUV_END_DECLS

#endif
