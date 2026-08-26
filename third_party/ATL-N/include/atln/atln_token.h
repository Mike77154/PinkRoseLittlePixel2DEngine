#ifndef ATLN_TOKEN_H
#define ATLN_TOKEN_H

#include "atln_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ATLN_TokenKind {
    ATLN_TK_EOF = 0,
    ATLN_TK_ERROR,
    ATLN_TK_NEWLINE,
    ATLN_TK_INDENT,
    ATLN_TK_DEDENT,
    ATLN_TK_IDENTIFIER,
    ATLN_TK_NUMBER,
    ATLN_TK_STRING,
    ATLN_TK_COLON,
    ATLN_TK_COMMA,
    ATLN_TK_DOT,
    ATLN_TK_LPAREN,
    ATLN_TK_RPAREN,
    ATLN_TK_EQUAL,
    ATLN_TK_PLUS,
    ATLN_TK_MINUS,
    ATLN_TK_STAR,
    ATLN_TK_SLASH,
    ATLN_TK_LBRACE,
    ATLN_TK_RBRACE,
    ATLN_TK_LBRACKET,
    ATLN_TK_RBRACKET,
    ATLN_TK_SEMICOLON,
    ATLN_TK_KW_TRANSFORM,
    ATLN_TK_KW_IMAGE,
    ATLN_TK_KW_SHOW,
    ATLN_TK_KW_SCENE,
    ATLN_TK_KW_BLOCK,
    ATLN_TK_KW_PASS,
    ATLN_TK_KW_PAUSE,
    ATLN_TK_KW_REPEAT,
    ATLN_TK_KW_PARALLEL,
    ATLN_TK_KW_CHOICE,
    ATLN_TK_KW_ANIMATION,
    ATLN_TK_KW_ON,
    ATLN_TK_KW_CONTAINS,
    ATLN_TK_KW_FUNCTION,
    ATLN_TK_KW_TIME,
    ATLN_TK_KW_EVENT,
    ATLN_TK_KW_WARP,
    ATLN_TK_KW_WITH,
    ATLN_TK_KW_KNOT,
    ATLN_TK_KW_CLOCKWISE,
    ATLN_TK_KW_COUNTERCLOCKWISE,
    ATLN_TK_KW_CIRCLES
} ATLN_TokenKind;

typedef struct ATLN_Token {
    ATLN_TokenKind kind;
    ATLN_Span lexeme;
    ATLN_Fixed fixed_value;
    int line;
    int column;
} ATLN_Token;

const char *atln_token_kind_name(ATLN_TokenKind kind);

#ifdef __cplusplus
}
#endif

#endif
