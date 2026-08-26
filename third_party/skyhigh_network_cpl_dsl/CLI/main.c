#include <stdio.h>
#include <string.h>

#include "arena.h"
#include "symtab.h"
#include "token.h"
#include "lexer.h"
#include "ast.h"
#include "parser.h"
#include "ir.h"
#include "compiler.h"
#include "bytecode.h"
#include "runtime.h"
#include "vm.h"
#include "semantics.h"
#include "io.h"

#define CPL_SOURCE_CAPACITY (64u * 1024u)

static void print_usage(const char *argv0)
{
    fprintf(stderr,
        "usage: %s [--dump-tokens] [--dump-ast] [--dump-ir] [--dump-bc] [--profile NAME] file.dsl [event...]\n",
        argv0);
}

int main(int argc, char **argv)
{
    static Arena arena;
    static Symtab symtab;
    static TokenStream tokens;
    static Lexer lexer;
    static Parser parser;
    static Program program;
    static IrProgram ir;
    static Bytecode bc;
    static Runtime runtime;
    static char source[CPL_SOURCE_CAPACITY];
    static char error[256];
    const char *file_path;
    int argi;
    int dump_tokens;
    int dump_ast;
    int dump_ir;
    int dump_bc;
    int profile_name_sym;
    const char *profile_name_text;
    int profile_index;

    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    dump_tokens = 0;
    dump_ast = 0;
    dump_ir = 0;
    dump_bc = 0;
    profile_name_sym = 0;
    profile_name_text = (const char *)0;
    file_path = (const char *)0;

    argi = 1;
    while (argi < argc) {
        if (strcmp(argv[argi], "--dump-tokens") == 0) {
            dump_tokens = 1;
            ++argi;
        } else if (strcmp(argv[argi], "--dump-ast") == 0) {
            dump_ast = 1;
            ++argi;
        } else if (strcmp(argv[argi], "--dump-ir") == 0) {
            dump_ir = 1;
            ++argi;
        } else if (strcmp(argv[argi], "--dump-bc") == 0) {
            dump_bc = 1;
            ++argi;
        } else if (strcmp(argv[argi], "--profile") == 0) {
            ++argi;
            if (argi >= argc) {
                print_usage(argv[0]);
                return 1;
            }
            profile_name_text = argv[argi];
            ++argi;
        } else {
            file_path = argv[argi];
            ++argi;
            break;
        }
    }

    if (file_path == (const char *)0) {
        print_usage(argv[0]);
        return 1;
    }

    arena_init(&arena);
    symtab_init(&symtab, &arena);

    if (profile_name_text != (const char *)0) {
        profile_name_sym = symtab_intern(&symtab, profile_name_text);
        if (profile_name_sym == 0) {
            fprintf(stderr, "symbol table exhausted while interning profile name\n");
            return 1;
        }
    }

    if (!io_read_file(file_path, source, sizeof(source), error, sizeof(error))) {
        fprintf(stderr, "error: %s\n", error);
        return 1;
    }

    if (!lexer_lex(&lexer, source, &symtab, &tokens)) {
        fprintf(stderr, "lexer error: %s\n", lexer.error);
        return 1;
    }

    if (dump_tokens) {
        puts("== TOKENS ==");
        lexer_dump(&tokens, &symtab, stdout);
        putchar('\n');
    }

    if (!parser_parse(&parser, &tokens, &arena, &symtab, &program)) {
        fprintf(stderr, "parser error: %s\n", parser.error);
        return 1;
    }

    if (!semantics_check_program(&program, &symtab, error, sizeof(error))) {
        fprintf(stderr, "%s\n", error);
        return 1;
    }

    if (dump_ast) {
        puts("== AST ==");
        ast_dump(&program, &symtab, stdout);
        putchar('\n');
    }

    if (!compiler_build_ir(&program, &ir, error, sizeof(error))) {
        fprintf(stderr, "compiler error: %s\n", error);
        return 1;
    }

    if (dump_ir) {
        puts("== IR ==");
        ir_dump(&ir, &symtab, stdout);
        putchar('\n');
    }

    if (!bytecode_from_ir(&ir, &bc, error, sizeof(error))) {
        fprintf(stderr, "bytecode error: %s\n", error);
        return 1;
    }

    if (dump_bc) {
        puts("== BYTECODE ==");
        bytecode_dump(&bc, &symtab, stdout);
        putchar('\n');
    }

    runtime_init(&runtime, &symtab);
    if (!vm_load(&bc, &runtime, error, sizeof(error))) {
        fprintf(stderr, "vm error: %s\n", error);
        return 1;
    }

    if (profile_name_sym == 0) {
        if (runtime.profile_count <= 0) {
            fprintf(stderr, "no profiles loaded\n");
            return 1;
        }
        profile_index = 0;
    } else {
        profile_index = runtime_find_profile(&runtime, profile_name_sym);
        if (profile_index < 0) {
            fprintf(stderr, "profile '%s' not found\n", symtab_get(&symtab, profile_name_sym));
            return 1;
        }
    }

    puts("== RUNTIME (initial) ==");
    runtime_dump(&runtime, stdout);

    while (argi < argc) {
        int event_sym;
        event_sym = symtab_intern(&symtab, argv[argi]);
        if (event_sym == 0) {
            fprintf(stderr, "symbol table exhausted while interning event '%s'\n", argv[argi]);
            return 1;
        }
        if (!runtime_dispatch_event(&runtime, profile_index, event_sym, error, sizeof(error))) {
            fprintf(stderr, "runtime error while dispatching '%s': %s\n", argv[argi], error);
            return 1;
        }
        printf("\n== after event: (%s) ==\n", argv[argi]);
        runtime_dump(&runtime, stdout);
        ++argi;
    }

    return 0;
}
