#ifndef ATLN_PARSER_H
#define ATLN_PARSER_H

#include "atln_registry.h"
#include "atln_lexer.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_Parser {
    ATLN_Lexer lexer;
    ATLN_Token current;
    ATLN_Arena *arena;
    ATLN_Symtab *symtab;
    const ATLN_Registry *registry;
    ATLN_Diagnostic *diag;
} ATLN_Parser;

void atln_parser_init(ATLN_Parser *parser, ATLN_Arena *arena, ATLN_Symtab *symtab, const ATLN_Registry *registry, const char *source, int source_length, ATLN_Diagnostic *diag);
ATLN_Result atln_parse_program(ATLN_Parser *parser, ATLN_AstProgram *out_program);

#ifdef __cplusplus
}
#endif

#endif
