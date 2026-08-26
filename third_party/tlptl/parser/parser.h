#ifndef GK_PARSER_H
#define GK_PARSER_H

#include "lexer.h"
#include "ast.h"

typedef struct GK_Parser
{
    const GK_TokenBuffer *tokens;
    int                   position;
    GK_Ast               *ast;
    GK_Arena             *arena;
    int                   current_object;
    int                   current_event;
    int                   current_rule;
} GK_Parser;

void gk_parser_init(GK_Parser *parser, const GK_TokenBuffer *tokens, GK_Ast *ast, GK_Arena *arena);
int  gk_parser_parse(GK_Parser *parser, GK_Error *error);

#endif
