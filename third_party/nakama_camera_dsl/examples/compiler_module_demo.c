#include <stdio.h>
#include "nakama_camera_dsl/nkd_compiler.h"
#include "nakama_camera_dsl/nkd_bytecode.h"
#include "nakama_camera_dsl/nkd_program.h"

int main(void)
{
    static const char source[] =
        "scene { viewport 320 240 camera main perspective 70 1 256 pos main 0 2 -10 }\n"
        "tick { yaw main 2 }\n";
    static char dump[NKD_DUMP_CHARS];
    nkd_compiler compiler;
    nkd_program *program;

    nkd_compiler_init(&compiler);
    if (!nkd_compiler_compile(&compiler, source)) {
        printf("compile error: %s\n", nkd_compiler_error(&compiler));
        return 1;
    }

    program = nkd_compiler_program(&compiler);
    nkd_dump_bytecode(program, dump, NKD_DUMP_CHARS);
    printf("stage=%d\n", nkd_compiler_stage(&compiler));
    printf("%s", dump);
    return 0;
}
