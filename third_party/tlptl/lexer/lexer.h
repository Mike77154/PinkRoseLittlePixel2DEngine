#ifndef GK_LEXER_H
#define GK_LEXER_H

#include "token.h"

typedef struct GK_Lexer
{
    const char *source;
    int         length;
    int         position;
    int         line;
    int         column;
} GK_Lexer;

typedef struct GK_TokenBuffer
{
    GK_Token tokens[GK_MAX_TOKENS];
    int      count;
} GK_TokenBuffer;

void gk_lexer_init(GK_Lexer *lexer, const char *source);
int  gk_lexer_next(GK_Lexer *lexer, GK_Token *out_token, GK_Error *error);
int  gk_lex_all(const char *source, GK_TokenBuffer *buffer, GK_Error *error);

#endif
