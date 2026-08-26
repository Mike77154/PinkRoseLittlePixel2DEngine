#include "compiler.h"

#include "lexer.h"
#include "parser.h"
#include "ast.h"
#include "ir.h"

int gk_compiler_compile_source(const char *source, GK_Arena *arena, GK_BytecodeProgram *program, GK_Error *error)
{
    GK_TokenBuffer tokens;
    GK_Ast ast;
    GK_Parser parser;
    GK_Ir ir;
    if (gk_lex_all(source, &tokens, error) != GK_OK) return GK_ERROR;
    gk_ast_init(&ast, arena);
    gk_parser_init(&parser, &tokens, &ast, arena);
    if (gk_parser_parse(&parser, error) != GK_OK) return GK_ERROR;
    gk_ir_init(&ir, arena);
    if (gk_ir_from_ast(&ast, &ir, error) != GK_OK) return GK_ERROR;
    gk_bytecode_init(program, arena);
    return gk_bytecode_from_ir(&ir, program, error);
}
