#ifndef LUMI_TOKEN_H
#define LUMI_TOKEN_H

#include "lumi_span.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum lumi_token_kind {
    LUMI_TOK_EOF = 0,
    LUMI_TOK_NEWLINE,
    LUMI_TOK_IDENT,
    LUMI_TOK_INT,
    LUMI_TOK_FIXED,
    LUMI_TOK_STRING,

    LUMI_TOK_ARROW,
    LUMI_TOK_FATARROW,
    LUMI_TOK_EQ,
    LUMI_TOK_PLUSEQ,
    LUMI_TOK_MINUSEQ,
    LUMI_TOK_EQEQ,
    LUMI_TOK_NEQ,
    LUMI_TOK_LT,
    LUMI_TOK_LTE,
    LUMI_TOK_GT,
    LUMI_TOK_GTE,
    LUMI_TOK_COLON,
    LUMI_TOK_COMMA,
    LUMI_TOK_DOT,
    LUMI_TOK_LPAREN,
    LUMI_TOK_RPAREN,
    LUMI_TOK_LBRACE,
    LUMI_TOK_RBRACE,
    LUMI_TOK_LBRACKET,
    LUMI_TOK_RBRACKET,

    LUMI_TOK_KW_WHEN,
    LUMI_TOK_KW_WHILE,
    LUMI_TOK_KW_ON,
    LUMI_TOK_KW_BEGIN,
    LUMI_TOK_KW_DO,
    LUMI_TOK_KW_END,
    LUMI_TOK_KW_SHOW,
    LUMI_TOK_KW_IF,
    LUMI_TOK_KW_TRUE,
    LUMI_TOK_KW_FALSE,
    LUMI_TOK_KW_NULL,
    LUMI_TOK_KW_ELSE,
    LUMI_TOK_KW_THEN,
    LUMI_TOK_KW_GO,
    LUMI_TOK_KW_FUNCTION,
    LUMI_TOK_KW_SPEED,
    LUMI_TOK_KW_BEHAVIOR,
    LUMI_TOK_KW_INPUT,
    LUMI_TOK_KW_BUTTON,
    LUMI_TOK_KW_NOTE,
    LUMI_TOK_KW_REPEAT,
    LUMI_TOK_KW_TIMES,
    LUMI_TOK_KW_FOREVER,
    LUMI_TOK_KW_EVERY,
    LUMI_TOK_KW_WAIT,
    LUMI_TOK_KW_RESTART,
    LUMI_TOK_KW_SCENE,
    LUMI_TOK_KW_SCREEN,
    LUMI_TOK_KW_TASK,
    LUMI_TOK_KW_APP,
    LUMI_TOK_KW_FLOW,
    LUMI_TOK_KW_LET,
    LUMI_TOK_KW_SET,
    LUMI_TOK_KW_EMIT,
    LUMI_TOK_KW_CALL,
    LUMI_TOK_KW_RETURN,
    LUMI_TOK_KW_AND,
    LUMI_TOK_KW_OR,
    LUMI_TOK_KW_NOT
} lumi_token_kind;

typedef struct lumi_token {
    lumi_token_kind kind;
    lumi_u16        len;
    lumi_u32        line;
    lumi_u32        col;
    const char*     start;
} lumi_token;

lumi_slice lumi_token_as_slice(const lumi_token* t);
lumi_span  lumi_token_span(const lumi_token* t);
lumi_bool  lumi_token_is_word(lumi_token_kind k);
lumi_bool  lumi_token_is_block_keyword(lumi_token_kind k);
const char* lumi_token_kind_name(lumi_token_kind k);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_TOKEN_H */
