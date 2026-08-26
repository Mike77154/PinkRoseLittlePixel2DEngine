#include <stdio.h>
#include "nakama_camera_dsl/nakama_camera_dsl.h"
#include "nakama_camera_dsl/nkd_cli.h"
#include "nakama_camera_dsl/nkd_io.h"

static char nkd_cli_source[NKD_CLI_SOURCE_CHARS];
static char nkd_cli_dump[NKD_DUMP_CHARS];

static void nkd_cli_fx_print(const char *label, nkd_fx value)
{
    char text[48];
    nkd_fx_to_text(value, text, (int) sizeof(text));
    printf("%s%s", label, text);
}

static void nkd_cli_vec_print(const char *label, nkd_vec3 v)
{
    printf("%s", label);
    nkd_cli_fx_print("", v.x);
    printf(" ");
    nkd_cli_fx_print("", v.y);
    printf(" ");
    nkd_cli_fx_print("", v.z);
}

static void nkd_cli_print_vm(const nkd_vm *vm)
{
    int i;
    const nkd_camera *cam;
    printf("cameras=%d active=%d\n", nkd_vm_camera_count(vm), nkd_vm_active_camera(vm));
    for (i = 0; i < NKD_MAX_CAMERAS; ++i) {
        cam = nkd_vm_camera(vm, i);
        if (cam != 0) {
            printf("camera[%d] name=%s mode=%s viewport=%dx%d ", i, cam->name, nkd_mode_name(cam->mode), cam->viewport_w, cam->viewport_h);
            nkd_cli_vec_print("pos=", cam->position);
            printf(" ");
            nkd_cli_vec_print("target=", cam->target);
            printf(" ");
            nkd_cli_vec_print("rot=", cam->rotation);
            printf(" ");
            nkd_cli_fx_print("zoom=", cam->zoom);
            printf("\n");
        }
    }
    for (i = 0; i < nkd_vm_log_count(vm); ++i) {
        printf("log[%d]=%s\n", i, nkd_vm_log(vm, i));
    }
}

static void nkd_cli_usage(void)
{
    printf("nakama_camera_dsl <file.nkd> [--tokens|--ast|--ir|--bc|--c|--run]\n");
}

int nkd_cli_main(int argc, char **argv)
{
    const char *path;
    const char *mode;
    nkd_runtime rt;
    int ok;

    if (argc < 2) {
        nkd_cli_usage();
        return 1;
    }

    path = argv[1];
    mode = "--run";
    if (argc >= 3) {
        mode = argv[2];
    }

    if (!nkd_io_read_file(path, nkd_cli_source, NKD_CLI_SOURCE_CHARS, 0)) {
        printf("could not read: %s\n", path);
        return 1;
    }

    nkd_runtime_init(&rt, 320, 240);
    ok = nkd_runtime_build(&rt, nkd_cli_source);
    if (!ok) {
        printf("compile error: %s\n", nkd_program_error(&rt.program));
        return 1;
    }

    if (nkd_text_eq(mode, "--tokens")) {
        nkd_dump_tokens(&rt.program, nkd_cli_dump, NKD_DUMP_CHARS);
        printf("%s", nkd_cli_dump);
        return 0;
    }
    if (nkd_text_eq(mode, "--ast")) {
        nkd_dump_ast(&rt.program, nkd_cli_dump, NKD_DUMP_CHARS);
        printf("%s", nkd_cli_dump);
        return 0;
    }
    if (nkd_text_eq(mode, "--ir")) {
        nkd_dump_ir(&rt.program, nkd_cli_dump, NKD_DUMP_CHARS);
        printf("%s", nkd_cli_dump);
        return 0;
    }
    if (nkd_text_eq(mode, "--bc")) {
        nkd_dump_bytecode(&rt.program, nkd_cli_dump, NKD_DUMP_CHARS);
        printf("%s", nkd_cli_dump);
        return 0;
    }
    if (nkd_text_eq(mode, "--c")) {
        nkd_transpile_bytecode_as_c(&rt.program, nkd_cli_dump, NKD_DUMP_CHARS);
        printf("%s", nkd_cli_dump);
        return 0;
    }

    if (!nkd_runtime_start(&rt)) {
        printf("vm init failed\n");
        return 1;
    }
    if (!nkd_runtime_tick(&rt)) {
        printf("vm tick failed\n");
        return 1;
    }
    nkd_cli_print_vm(&rt.vm);
    return 0;
}
