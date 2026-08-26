#ifndef CPL_LEXER_H
#define CPL_LEXER_H

#include <stdio.h>

#include "symtab.h"
#include "token.h"

typedef struct Lexer {
    const char *source;
    Symtab *symtab;
    TokenStream *out;
    char error[256];
} Lexer;

int lexer_lex(Lexer *lexer, const char *source, Symtab *symtab, TokenStream *out);
void lexer_dump(const TokenStream *tokens, const Symtab *symtab, FILE *out);

#endif
