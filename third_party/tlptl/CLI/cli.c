
#include "common.h"
#include "arena.h"
#include "token.h"
#include "lexer.h"
#include "ast.h"
#include "parser.h"
#include "ir.h"
#include "bytecode.h"
#include "runtime.h"
#include "vm.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void gk_cli_print_error(const GK_Error *error)
{
    fprintf(stderr, "error");
    if (error->line > 0)
    {
        fprintf(stderr, " at %d:%d", error->line, error->column);
    }
    fprintf(stderr, ": %s\n", error->message);
}

static int gk_cli_append_text(char *buffer, int capacity, int *length, const char *text, GK_Error *error)
{
    int text_len;
    text_len = (int)strlen(text);
    if (*length + text_len >= capacity)
    {
        gk_error_set(error, 0, 0, "preprocessed source too large %s%s", "", "");
        return GK_ERROR;
    }
    memcpy(buffer + *length, text, (size_t)text_len);
    *length += text_len;
    buffer[*length] = '\0';
    return GK_OK;
}

static int gk_cli_append_char(char *buffer, int capacity, int *length, char ch, GK_Error *error)
{
    if (*length + 1 >= capacity)
    {
        gk_error_set(error, 0, 0, "preprocessed source too large %s%s", "", "");
        return GK_ERROR;
    }
    buffer[*length] = ch;
    *length += 1;
    buffer[*length] = '\0';
    return GK_OK;
}

static void gk_cli_path_dirname(const char *path, char *out_dir, int capacity)
{
    const char *slash;
    int len;

    slash = strrchr(path, '/');
    if (!slash)
    {
        if (capacity > 0)
        {
            out_dir[0] = '.';
            if (capacity > 1)
            {
                out_dir[1] = '\0';
            }
        }
        return;
    }

    len = (int)(slash - path);
    if (len <= 0)
    {
        len = 1;
    }
    if (len >= capacity)
    {
        len = capacity - 1;
    }
    memcpy(out_dir, path, (size_t)len);
    out_dir[len] = '\0';
}

static int gk_cli_path_join(const char *base_path, const char *include_path, char *out_path, int capacity, GK_Error *error)
{
    char dir[GK_MAX_PATH];
    int dir_len;
    int inc_len;

    if (include_path[0] == '/')
    {
        if ((int)strlen(include_path) >= capacity)
        {
            gk_error_set(error, 0, 0, "include path too long %s%s", include_path, "");
            return GK_ERROR;
        }
        strcpy(out_path, include_path);
        return GK_OK;
    }

    gk_cli_path_dirname(base_path, dir, sizeof(dir));
    dir_len = (int)strlen(dir);
    inc_len = (int)strlen(include_path);

    if (dir_len + 1 + inc_len >= capacity)
    {
        gk_error_set(error, 0, 0, "include path too long %s%s", include_path, "");
        return GK_ERROR;
    }

    strcpy(out_path, dir);
    if (dir_len > 0 && out_path[dir_len - 1] != '/')
    {
        out_path[dir_len] = '/';
        out_path[dir_len + 1] = '\0';
    }
    strcat(out_path, include_path);
    return GK_OK;
}

static int gk_cli_parse_include_line(const char *line, char *out_include, int capacity)
{
    const char *p;
    int len;

    p = line;
    while (*p == ' ' || *p == '\t')
    {
        p += 1;
    }

    if (!gk_strneq(p, "include", 7))
    {
        return 0;
    }
    p += 7;
    if (!(*p == ' ' || *p == '\t'))
    {
        return 0;
    }
    while (*p == ' ' || *p == '\t')
    {
        p += 1;
    }
    if (*p == '\0' || *p == '#')
    {
        return 0;
    }

    len = 0;
    if (*p == '"')
    {
        p += 1;
        while (*p && *p != '"' && len + 1 < capacity)
        {
            out_include[len++] = *p++;
        }
        if (*p != '"')
        {
            return 0;
        }
    }
    else
    {
        while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n' && *p != '#' && len + 1 < capacity)
        {
            out_include[len++] = *p++;
        }
    }

    out_include[len] = '\0';
    return len > 0;
}


static int gk_cli_load_source_recursive(const char *path, char *out_source, int capacity, int *io_length, char include_stack[GK_MAX_INCLUDE_DEPTH][GK_MAX_PATH], int depth, GK_Error *error)
{
    char resolved_include[GK_MAX_PATH];
    char include_name[GK_MAX_PATH];
    char line[GK_MAX_INCLUDE_LINE];
    FILE *file;
    int i;

    if (depth >= GK_MAX_INCLUDE_DEPTH)
    {
        gk_error_set(error, 0, 0, "include depth exceeded %s%s", path, "");
        return GK_ERROR;
    }

    for (i = 0; i < depth; ++i)
    {
        if (gk_streq(include_stack[i], path))
        {
            gk_error_set(error, 0, 0, "include cycle detected %s%s", path, "");
            return GK_ERROR;
        }
    }

    if ((int)strlen(path) >= GK_MAX_PATH)
    {
        gk_error_set(error, 0, 0, "path too long %s%s", path, "");
        return GK_ERROR;
    }
    strcpy(include_stack[depth], path);

    file = fopen(path, "rb");
    if (!file)
    {
        gk_error_set(error, 0, 0, "could not open source %s%s", path, "");
        return GK_ERROR;
    }

    while (fgets(line, (int)sizeof(line), file))
    {
        if (gk_cli_parse_include_line(line, include_name, sizeof(include_name)))
        {
            if (gk_cli_path_join(path, include_name, resolved_include, sizeof(resolved_include), error) != GK_OK)
            {
                fclose(file);
                return GK_ERROR;
            }
            if (gk_cli_load_source_recursive(resolved_include, out_source, capacity, io_length, include_stack, depth + 1, error) != GK_OK)
            {
                fclose(file);
                return GK_ERROR;
            }
        }
        else
        {
            if (gk_cli_append_text(out_source, capacity, io_length, line, error) != GK_OK)
            {
                fclose(file);
                return GK_ERROR;
            }
            if (*io_length > 0 && out_source[*io_length - 1] != '\n')
            {
                if (gk_cli_append_char(out_source, capacity, io_length, '\n', error) != GK_OK)
                {
                    fclose(file);
                    return GK_ERROR;
                }
            }
        }
    }

    fclose(file);
    return GK_OK;
}

static int gk_cli_load_source(const char *path, char *out_source, int capacity, GK_Error *error)
{
    char include_stack[GK_MAX_INCLUDE_DEPTH][GK_MAX_PATH];
    int length;

    length = 0;
    out_source[0] = '\0';
    return gk_cli_load_source_recursive(path, out_source, capacity, &length, include_stack, 0, error);
}

static int gk_cli_compile_source(const char *source, GK_Arena *arena, GK_TokenBuffer *tokens, GK_Ast *ast, GK_Ir *ir, GK_BytecodeProgram *bytecode, GK_Error *error)
{
    GK_Parser parser;

    gk_arena_reset(arena);
    gk_ast_init(ast, arena);
    gk_ir_init(ir, arena);
    gk_bytecode_init(bytecode, arena);

    if (gk_lex_all(source, tokens, error) != GK_OK)
    {
        return GK_ERROR;
    }

    gk_parser_init(&parser, tokens, ast, arena);
    if (gk_parser_parse(&parser, error) != GK_OK)
    {
        return GK_ERROR;
    }

    if (gk_ir_from_ast(ast, ir, error) != GK_OK)
    {
        return GK_ERROR;
    }

    if (gk_bytecode_from_ir(ir, bytecode, error) != GK_OK)
    {
        return GK_ERROR;
    }

    return GK_OK;
}

static void gk_cli_usage(void)
{
    printf("TLPTL gatekeeper DSL CLI\n");
    printf("usage:\n");
    printf("  tlptl bindings\n");
    printf("  tlptl pre <file.tlptl>\n");
    printf("  tlptl lex <file.tlptl>\n");
    printf("  tlptl ast <file.tlptl>\n");
    printf("  tlptl ir <file.tlptl>\n");
    printf("  tlptl bc <file.tlptl>\n");
    printf("  tlptl compile <file.tlptl> <out.gkbc>\n");
    printf("  tlptl validate <file.tlptl>\n");
    printf("  tlptl run <file.tlptl> <object> <event> [--key item] [--flag name|name=value] [--var name=value] [--input value] [--trace]\n");
    printf("  tlptl runbc <file.gkbc> <object> <event> [--key item] [--flag name|name=value] [--var name=value] [--input value] [--trace]\n");
}

static void gk_cli_set_named_value(GK_Runtime *runtime, const char *spec, int as_flag)
{
    char buffer[GK_MAX_PATH];
    char *equals;
    GK_Value value;

    if ((int)strlen(spec) >= (int)sizeof(buffer))
    {
        return;
    }
    strcpy(buffer, spec);
    equals = strchr(buffer, '=');

    if (as_flag)
    {
        if (equals)
        {
            *equals = '\0';
            gk_runtime_set_flag(runtime, buffer, gk_is_false_name(equals + 1) ? 0 : 1);
        }
        else
        {
            gk_runtime_set_flag(runtime, buffer, 1);
        }
        return;
    }

    if (!equals)
    {
        return;
    }

    *equals = '\0';
    memset(&value, 0, sizeof(value));
    if (gk_is_true_name(equals + 1) || gk_is_false_name(equals + 1))
    {
        value.kind = GK_VALUE_BOOL;
        value.int_value = gk_is_true_name(equals + 1) ? 1 : 0;
    }
    else
    {
        const char *p;
        int numeric;

        numeric = 1;
        p = equals + 1;
        if (*p == '-' || *p == '+')
        {
            p += 1;
        }
        if (*p == '\0')
        {
            numeric = 0;
        }
        while (*p)
        {
            if (*p < '0' || *p > '9')
            {
                numeric = 0;
                break;
            }
            p += 1;
        }

        if (numeric)
        {
            value.kind = GK_VALUE_INT;
            value.int_value = strtol(equals + 1, (char **)0, 10);
        }
        else
        {
            value.kind = GK_VALUE_STRING;
            value.str_value = equals + 1;
        }
    }

    gk_runtime_set_var(runtime, buffer, &value);
}

static void gk_cli_apply_runtime_options(GK_Runtime *runtime, int argc, char **argv, int start)
{
    int i;
    for (i = start; i < argc; ++i)
    {
        if (gk_streq(argv[i], "--key") && i + 1 < argc)
        {
            gk_runtime_add_inventory(runtime, argv[++i]);
        }
        else if (gk_streq(argv[i], "--flag") && i + 1 < argc)
        {
            gk_cli_set_named_value(runtime, argv[++i], 1);
        }
        else if (gk_streq(argv[i], "--var") && i + 1 < argc)
        {
            gk_cli_set_named_value(runtime, argv[++i], 0);
        }
        else if (gk_streq(argv[i], "--input") && i + 1 < argc)
        {
            runtime->input_value = argv[++i];
        }
        else if (gk_streq(argv[i], "--trace"))
        {
            runtime->trace_enabled = 1;
        }
    }
}

int main(int argc, char **argv)
{
    static char source[GK_MAX_SOURCE_SIZE];
    static unsigned char arena_memory[GK_ARENA_CAPACITY];
    GK_Arena arena;
    GK_Error error;
    GK_TokenBuffer tokens;
    GK_Ast ast;
    GK_Ir ir;
    GK_BytecodeProgram bytecode;
    GK_RuntimeRegistry registry;
    GK_BoundProgram bound;
    GK_Runtime runtime;
    GK_VM vm;
    int i;

    memset(&error, 0, sizeof(error));
    gk_arena_init(&arena, arena_memory, sizeof(arena_memory));

    if (argc < 2)
    {
        gk_cli_usage();
        return 1;
    }

    if (gk_streq(argv[1], "bindings"))
    {
        gk_runtime_registry_init(&registry);
        gk_runtime_register_default_bindings(&registry);
        gk_runtime_print_bindings(&registry);
        return 0;
    }

    if (argc < 3)
    {
        gk_cli_usage();
        return 1;
    }

    if (gk_streq(argv[1], "pre"))
    {
        if (gk_cli_load_source(argv[2], source, sizeof(source), &error) != GK_OK)
        {
            gk_cli_print_error(&error);
            return 1;
        }
        printf("%s", source);
        return 0;
    }

    if (gk_streq(argv[1], "lex"))
    {
        if (gk_cli_load_source(argv[2], source, sizeof(source), &error) != GK_OK)
        {
            gk_cli_print_error(&error);
            return 1;
        }
        if (gk_lex_all(source, &tokens, &error) != GK_OK)
        {
            gk_cli_print_error(&error);
            return 1;
        }
        for (i = 0; i < tokens.count; ++i)
        {
            gk_token_print(&tokens.tokens[i]);
        }
        return 0;
    }

    if (gk_streq(argv[1], "runbc"))
    {
        if (argc < 5)
        {
            gk_cli_usage();
            return 1;
        }

        gk_arena_reset(&arena);
        if (gk_bytecode_load(&bytecode, &arena, argv[2], &error) != GK_OK)
        {
            gk_cli_print_error(&error);
            return 1;
        }

        gk_runtime_registry_init(&registry);
        gk_runtime_register_default_bindings(&registry);
        if (gk_runtime_bind_program(&bytecode, &registry, &bound, &error) != GK_OK)
        {
            gk_cli_print_error(&error);
            return 1;
        }

        gk_runtime_init(&runtime, &registry, &bound);
        gk_cli_apply_runtime_options(&runtime, argc, argv, 5);
        gk_vm_init(&vm);

        if (gk_vm_run_event(&vm, &runtime, &bound, argv[3], argv[4], &error) != GK_OK)
        {
            gk_cli_print_error(&error);
            return 1;
        }

        gk_runtime_dump_state(&runtime);
        return 0;
    }

    if (gk_cli_load_source(argv[2], source, sizeof(source), &error) != GK_OK)
    {
        gk_cli_print_error(&error);
        return 1;
    }

    if (gk_cli_compile_source(source, &arena, &tokens, &ast, &ir, &bytecode, &error) != GK_OK)
    {
        gk_cli_print_error(&error);
        return 1;
    }

    if (gk_streq(argv[1], "validate"))
    {
        gk_runtime_registry_init(&registry);
        gk_runtime_register_default_bindings(&registry);
        if (gk_runtime_bind_program(&bytecode, &registry, &bound, &error) != GK_OK)
        {
            gk_cli_print_error(&error);
            return 1;
        }
        printf("ok (%d objects, %d events, %d rules)\n", bytecode.object_count, bytecode.event_count, bytecode.rule_count);
        return 0;
    }

    if (gk_streq(argv[1], "ast"))
    {
        gk_ast_print(&ast);
        return 0;
    }

    if (gk_streq(argv[1], "ir"))
    {
        gk_ir_print(&ir);
        return 0;
    }

    if (gk_streq(argv[1], "bc"))
    {
        gk_bytecode_print(&bytecode);
        return 0;
    }

    if (gk_streq(argv[1], "compile"))
    {
        if (argc < 4)
        {
            gk_cli_usage();
            return 1;
        }
        if (gk_bytecode_save(&bytecode, argv[3], &error) != GK_OK)
        {
            gk_cli_print_error(&error);
            return 1;
        }
        printf("wrote %s\n", argv[3]);
        return 0;
    }

    if (gk_streq(argv[1], "run"))
    {
        if (argc < 5)
        {
            gk_cli_usage();
            return 1;
        }

        gk_runtime_registry_init(&registry);
        gk_runtime_register_default_bindings(&registry);
        if (gk_runtime_bind_program(&bytecode, &registry, &bound, &error) != GK_OK)
        {
            gk_cli_print_error(&error);
            return 1;
        }

        gk_runtime_init(&runtime, &registry, &bound);
        gk_cli_apply_runtime_options(&runtime, argc, argv, 5);
        gk_vm_init(&vm);

        if (gk_vm_run_event(&vm, &runtime, &bound, argv[3], argv[4], &error) != GK_OK)
        {
            gk_cli_print_error(&error);
            return 1;
        }

        gk_runtime_dump_state(&runtime);
        return 0;
    }

    gk_cli_usage();
    return 1;
}
