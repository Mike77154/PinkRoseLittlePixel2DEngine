#ifndef GS_TOKEN_H
#define GS_TOKEN_H

#include "gs_types.h"

typedef enum GsTokKind
{
    GS_TOK_EOF = 0,
    GS_TOK_NL,
    GS_TOK_INDENT,
    GS_TOK_DEDENT,

    GS_TOK_ID,
    GS_TOK_NUMBER,
    GS_TOK_STRING,
    GS_TOK_UNIT,

    GS_TOK_COLON,
    GS_TOK_COMMA,
    GS_TOK_DOT,
    GS_TOK_DOTDOT,
    GS_TOK_AT,
    GS_TOK_HASH,
    GS_TOK_ARROW,
    GS_TOK_LPAREN,
    GS_TOK_RPAREN,

    GS_TOK_EQ,
    GS_TOK_EQEQ,
    GS_TOK_NEQ,
    GS_TOK_LT,
    GS_TOK_LE,
    GS_TOK_GT,
    GS_TOK_GE,

    GS_TOK_MOD_ADD,
    GS_TOK_MOD_SUB,
    GS_TOK_MOD_MUL,
    GS_TOK_MOD_DIV,
    GS_TOK_MOD_NOISE,

    GS_TOK_K_WORLD,
    GS_TOK_K_MATERIAL,
    GS_TOK_K_BODY,
    GS_TOK_K_ZONE,
    GS_TOK_K_RULE,
    GS_TOK_K_WHEN,
    GS_TOK_K_AND,
    GS_TOK_K_CALL,
    GS_TOK_K_ENTERS,
    GS_TOK_K_EXITS,
    GS_TOK_K_YES,
    GS_TOK_K_NO,
    GS_TOK_K_ON,
    GS_TOK_K_OFF,
    GS_TOK_K_AUTO
} GsTokKind;

typedef struct GsToken
{
    gs_u8  kind;
    gs_u16 line;
    gs_u16 col;
    gs_u16 sym;
    gs_u16 off;
    gs_u16 len;
    gs_f32 f32;
} GsToken;

const char *gs_tok_name(gs_u8 kind);

#endif
