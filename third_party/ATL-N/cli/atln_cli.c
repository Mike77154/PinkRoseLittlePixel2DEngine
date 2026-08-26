#include "atln/atln_cli.h"

#include <stdio.h>

static unsigned char g_arena_memory[ATLN_CLI_ARENA_SIZE];
static char g_source_memory[ATLN_CLI_SOURCE_MAX];

static int atln_cli_load_file(const char *path, char *buffer, long capacity, int *out_length)
{
    FILE *f;
    long n;
    if (path == 0 || buffer == 0 || out_length == 0) {
        return 1;
    }
    f = fopen(path, "rb");
    if (f == 0) {
        return 2;
    }
    n = (long) fread(buffer, 1U, (size_t) capacity - 1U, f);
    if (ferror(f)) {
        fclose(f);
        return 3;
    }
    fclose(f);
    buffer[n] = '\0';
    *out_length = (int) n;
    return 0;
}

static void atln_cli_print_span(ATLN_Span s)
{
    int i;
    i = 0;
    while (i < s.len) {
        putchar((unsigned char) s.ptr[i]);
        i = i + 1;
    }
}

static int atln_cli_check_file(const char *path)
{
    ATLN_Arena arena;
    ATLN_Program program;
    ATLN_Diagnostic diag;
    ATLN_BuildConfig cfg;
    ATLN_Result r;
    int len;
    int load;
    int i;
    load = atln_cli_load_file(path, g_source_memory, (long) ATLN_CLI_SOURCE_MAX, &len);
    if (load != 0) {
        printf("ATL-N: could not read file: %s\n", path);
        return 2;
    }
    atln_arena_init(&arena, g_arena_memory, sizeof(g_arena_memory));
    atln_build_config_default(&cfg);
    cfg.strict_renpy = ATLN_FALSE;
    r = atln_build_program(&arena, g_source_memory, len, &cfg, &program, &diag);
    if (r != ATLN_OK) {
        printf("ATL-N error %d at %d:%d: %s\n", (int) r, diag.line, diag.column, diag.message);
        return 1;
    }
    printf("ATL-N OK\n");
    printf("units: %d, bytecode: %d, values: %d, props: %d, handlers: %d\n", program.transform_count, program.bc.count, program.value_count, program.prop_count, program.handler_count);
    i = 0;
    while (i < program.transform_count) {
        printf("  unit[%d] ", i);
        atln_cli_print_span(atln_program_symbol_name(&program, program.transforms[i].name_symbol));
        printf(" entry=%d handlers=%d\n", program.transforms[i].entry_pc, program.transforms[i].handler_count);
        i = i + 1;
    }
    return 0;
}

int atln_cli_main(int argc, char **argv)
{
    if (argc < 3) {
        printf("usage: atln --check file.atl\n");
        return 2;
    }
    if (argv[1][0] == '-' && argv[1][1] == '-' && argv[1][2] == 'c') {
        return atln_cli_check_file(argv[2]);
    }
    printf("unknown command\n");
    return 2;
}

#ifndef ATLN_CLI_NO_MAIN
int main(int argc, char **argv)
{
    return atln_cli_main(argc, argv);
}
#endif
