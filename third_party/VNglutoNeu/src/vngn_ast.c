#include "vngn_ast.h"

void vngn_ast_init(VngnAst *ast)
{
    ast->count = 0;
}

int vngn_ast_push(VngnAst *ast, VngnAstKind kind, int name_sym, int raw_args_sym, int line)
{
    if (ast->count >= VNGN_MAX_AST_NODES) {
        return VNGN_ERR;
    }
    ast->nodes[ast->count].kind = kind;
    ast->nodes[ast->count].name_sym = name_sym;
    ast->nodes[ast->count].raw_args_sym = raw_args_sym;
    ast->nodes[ast->count].line = line;
    ast->count += 1;
    return ast->count - 1;
}

void vngn_dump_ast(FILE *out, const VngnAst *ast, const VngnSymtab *symtab)
{
    int i;
    const char *kind_name;

    for (i = 0; i < ast->count; ++i) {
        kind_name = (ast->nodes[i].kind == VNGN_AST_BIND_STMT) ? "BIND" : "STMT";
        fprintf(out, "%4d  %-4s  %-20s  %s\n",
                i,
                kind_name,
                vngn_symtab_text(symtab, ast->nodes[i].name_sym),
                vngn_symtab_text(symtab, ast->nodes[i].raw_args_sym));
    }
}
