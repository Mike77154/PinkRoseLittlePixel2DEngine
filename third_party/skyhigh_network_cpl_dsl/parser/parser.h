#ifndef CPL_PARSER_H
#define CPL_PARSER_H

#include "arena.h"
#include "ast.h"
#include "symtab.h"
#include "token.h"

typedef struct Parser {
    const TokenStream *tokens;
    int pos;
    Arena *arena;
    Symtab *symtab;
    char error[256];
} Parser;

int parser_parse(Parser *parser, const TokenStream *tokens, Arena *arena, Symtab *symtab, Program *out_program);

#endif
