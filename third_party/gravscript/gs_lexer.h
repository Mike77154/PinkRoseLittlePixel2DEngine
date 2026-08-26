#ifndef GS_LEXER_H
#define GS_LEXER_H

#include "gs_diag.h"
#include "gs_symtab.h"
#include "gs_token.h"

typedef struct GsLexer
{
    const char *src;
    gs_u32      len;
    gs_u32      pos;
    gs_u16      line;
    gs_u16      col;
    gs_bool     bol;
    gs_u16      indent[GS_MAX_INDENT];
    gs_u8       indent_top;
    GsSymtab   *symtab;
} GsLexer;

void gs_lexer_init(GsLexer *lx, const char *src, gs_u32 len, GsSymtab *st);
int gs_lex_all(GsLexer *lx, GsToken *out, gs_u16 cap, gs_u16 *count, GsDiag *diag);

#endif
