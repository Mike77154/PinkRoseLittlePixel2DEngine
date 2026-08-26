#ifndef VNGN_PARSER_H
#define VNGN_PARSER_H

#include "vngn_ast.h"

int vngn_parse(const char *source,
               const VngnToken *tokens,
               int token_count,
               VngnSymtab *symtab,
               VngnArena *arena,
               VngnAst *ast);

#endif
