#ifndef GK_SEMANTICS_H
#define GK_SEMANTICS_H

#include "ast.h"

int gk_semantics_validate_ast(const GK_Ast *ast, GK_Error *error);

#endif
