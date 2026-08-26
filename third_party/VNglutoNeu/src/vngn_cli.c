#include "vngn_api.h"
#include "vngn_bytecode.h"
#include "vngn_lexer.h"
#include "vngn_parser.h"
#include "vngn_transpiler.h"

static int vngn_read_file(const char *path, char *buffer, long capacity)
{
    FILE *fp;
    long nread;

    fp = fopen(path, "rb");
    if (fp == NULL) {
        return VNGN_ERR;
    }

    nread = (long)fread(buffer, 1u, (size_t)(capacity - 1L), fp);
    if (ferror(fp)) {
        fclose(fp);
        return VNGN_ERR;
    }
    buffer[nread] = '\0';
    fclose(fp);
    return (int)nread;
}

static void vngn_usage(FILE *out)
{
    fprintf(out, "VNglutoNeu CLI\n");
    fprintf(out, "usage: vngn [--tokens|--ast|--ir|--run] file.vngn\n");
}

int main(int argc, char **argv)
{
    static char source[VNGN_MAX_SOURCE_BYTES];
    static unsigned char arena_mem[VNGN_ARENA_BYTES];
    static VngnToken tokens[VNGN_MAX_TOKENS];
    VngnArena arena;
    VngnSymtab symtab;
    VngnBindings bindings;
    VngnAst ast;
    VngnProgram program;
    VngnRuntimeApi runtime_api;
    VngnVm vm;
    const char *mode;
    const char *path;
    int tok_count;
    int read_ok;

    if (argc < 2 || argc > 3) {
        vngn_usage(stderr);
        return 1;
    }

    if (argc == 2) {
        mode = "--run";
        path = argv[1];
    } else {
        mode = argv[1];
        path = argv[2];
    }

    read_ok = vngn_read_file(path, source, VNGN_MAX_SOURCE_BYTES);
    if (read_ok < 0) {
        fprintf(stderr, "error: could not read %s\n", path);
        return 1;
    }

    vngn_arena_init(&arena, arena_mem, VNGN_ARENA_BYTES);
    vngn_symtab_init(&symtab, &arena);
    vngn_bindings_init(&bindings);
    if (vngn_seed_default_aliases(&bindings, &symtab) != VNGN_OK) {
        fprintf(stderr, "error: could not seed default aliases\n");
        return 1;
    }

    if (vngn_api_bind_native_name(&bindings, &symtab, &arena, "print", vngn_api_native_print, NULL) != VNGN_OK) {
        fprintf(stderr, "error: could not bind native print\n");
        return 1;
    }

    if (vngn_api_bind_statement_alias(&bindings, &symtab, &arena, "echo", VNGN_OP_NATIVE) != VNGN_OK) {
        fprintf(stderr, "error: could not bind echo alias\n");
        return 1;
    }

    if (vngn_lex(source, tokens, VNGN_MAX_TOKENS, &tok_count) != VNGN_OK) {
        fprintf(stderr, "error: lex failed\n");
        return 1;
    }

    if (strcmp(mode, "--tokens") == 0) {
        vngn_dump_tokens(stdout, tokens, tok_count);
        return 0;
    }

    if (vngn_parse(source, tokens, tok_count, &symtab, &arena, &ast) != VNGN_OK) {
        fprintf(stderr, "error: parse failed\n");
        return 1;
    }

    if (strcmp(mode, "--ast") == 0) {
        vngn_dump_ast(stdout, &ast, &symtab);
        return 0;
    }

    if (vngn_transpile(&ast, &symtab, &arena, &bindings, &program) != VNGN_OK) {
        fprintf(stderr, "error: transpile failed\n");
        return 1;
    }

    if (strcmp(mode, "--ir") == 0) {
        vngn_dump_program(stdout, &program, &symtab);
        return 0;
    }

    if (strcmp(mode, "--run") != 0) {
        vngn_usage(stderr);
        return 1;
    }

    vngn_runtime_api_init(&runtime_api);
    vngn_vm_init(&vm, &program, &symtab, &bindings, &runtime_api);
    if (vngn_vm_run(&vm) != VNGN_OK) {
        fprintf(stderr, "error: vm execution failed\n");
        return 1;
    }

    return 0;
}
