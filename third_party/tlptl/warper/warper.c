#include "warper.h"

int gk_warper_identity(const GK_BytecodeProgram *in_program, GK_BytecodeProgram *out_program)
{
    if (!in_program || !out_program) return GK_ERROR;
    *out_program = *in_program;
    return GK_OK;
}
