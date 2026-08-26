#include "nakama_camera_dsl/nkd_stdlib.h"

static const char *nkd_stdlib_names[] = {
    "viewport",
    "camera",
    "use",
    "pos",
    "lookat",
    "move",
    "turn",
    "zoom",
    "let",
    "set",
    "add",
    "print"
};

int nkd_stdlib_function_count(void)
{
    return (int) (sizeof(nkd_stdlib_names) / sizeof(nkd_stdlib_names[0]));
}

const char *nkd_stdlib_function_name(int index)
{
    if (index < 0 || index >= nkd_stdlib_function_count()) {
        return "";
    }
    return nkd_stdlib_names[index];
}

const char *nkd_stdlib_default_scene(void)
{
    return "scene:\n  viewport 320 240\n  camera main perspective 70 1 256\n  pos main 0 2 -10\n  lookat main 0 0 0\nend\n";
}
