#ifndef VNGN_TOKEN_H
#define VNGN_TOKEN_H

#include "vngn_common.h"

typedef enum VngnTokenType {
    VNGN_TOK_EOF = 0,
    VNGN_TOK_IDENT,
    VNGN_TOK_STRING,
    VNGN_TOK_NUMBER,
    VNGN_TOK_NEWLINE,
    VNGN_TOK_COLON,
    VNGN_TOK_ARROW,
    VNGN_TOK_FATARROW,
    VNGN_TOK_EQUALS,
    VNGN_TOK_LPAREN,
    VNGN_TOK_RPAREN,
    VNGN_TOK_LBRACK,
    VNGN_TOK_RBRACK,
    VNGN_TOK_COMMA,
    VNGN_TOK_DOT,
    VNGN_TOK_OTHER
} VngnTokenType;

typedef struct VngnToken {
    VngnTokenType type;
    const char *begin;
    int length;
    int line;
    int column;
} VngnToken;

const char *vngn_token_type_name(VngnTokenType type);

#endif
