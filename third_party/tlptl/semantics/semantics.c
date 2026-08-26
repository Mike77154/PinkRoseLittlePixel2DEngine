#include "semantics.h"

int gk_semantics_validate_ast(const GK_Ast *ast, GK_Error *error)
{
    if (!ast)
    {
        gk_error_set(error, 0, 0, "missing AST %s%s", "", "");
        return GK_ERROR;
    }
    return GK_OK;
}
