#ifndef GK_TOKEN_H
#define GK_TOKEN_H

#include "common.h"

typedef enum GK_TokenKind
{
    GK_TOKEN_EOF = 0,
    GK_TOKEN_NEWLINE,
    GK_TOKEN_LBRACKET,
    GK_TOKEN_RBRACKET,
    GK_TOKEN_LPAREN,
    GK_TOKEN_RPAREN,
    GK_TOKEN_COLON,
    GK_TOKEN_EQUALS,
    GK_TOKEN_EQEQ,
    GK_TOKEN_NEQ,
    GK_TOKEN_LT,
    GK_TOKEN_LTE,
    GK_TOKEN_GT,
    GK_TOKEN_GTE,
    GK_TOKEN_BANG,
    GK_TOKEN_AT,
    GK_TOKEN_COMMA,
    GK_TOKEN_IDENT,
    GK_TOKEN_STRING,
    GK_TOKEN_NUMBER,
    GK_TOKEN_COMMENT,
    GK_TOKEN_UNKNOWN
} GK_TokenKind;

typedef struct GK_Token
{
    GK_TokenKind kind;
    const char  *text;
    int          length;
    int          line;
    int          column;
} GK_Token;

const char *gk_token_kind_name(GK_TokenKind kind);
void        gk_token_print(const GK_Token *token);

#endif
