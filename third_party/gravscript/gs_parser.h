#ifndef GS_PARSER_H
#define GS_PARSER_H

#include "gs_ast.h"
#include "gs_diag.h"
#include "gs_token.h"

typedef struct GsParser
{
    const GsToken *tok;
    gs_u16         count;
    gs_u16         at;
    GsAst         *ast;
    GsDiag        *diag;
} GsParser;

void gs_parser_init(GsParser *ps, const GsToken *tok, gs_u16 count, GsAst *ast, GsDiag *diag);
int gs_parse_module(GsParser *ps);

#endif
