#ifndef VNGN_AST_H
#define VNGN_AST_H

#include "vngn_bindings.h"
#include "vngn_token.h"

typedef enum VngnAstKind {
    VNGN_AST_STMT = 0,
    VNGN_AST_BIND_STMT
} VngnAstKind;

typedef struct VngnAstNode {
    VngnAstKind kind;
    int name_sym;
    int raw_args_sym;
    int line;
} VngnAstNode;

typedef struct VngnAst {
    VngnAstNode nodes[VNGN_MAX_AST_NODES];
    int count;
} VngnAst;

void vngn_ast_init(VngnAst *ast);
int vngn_ast_push(VngnAst *ast, VngnAstKind kind, int name_sym, int raw_args_sym, int line);
void vngn_dump_ast(FILE *out, const VngnAst *ast, const VngnSymtab *symtab);

#endif
