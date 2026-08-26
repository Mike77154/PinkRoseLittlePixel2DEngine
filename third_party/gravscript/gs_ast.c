#include "gs_ast.h"

void gs_ast_init(GsAst *ast)
{
    ast->path_seg_count = 0;
    ast->value_count = 0;
    ast->prop_count = 0;
    ast->decl_count = 0;
    ast->cond_count = 0;
    ast->effect_count = 0;
    ast->arg_count = 0;
    ast->rule_count = 0;
}
