#include "gs_build.h"

int gs_emit_bc(const GsIrInstr *ir, gs_u16 ir_count, GsModule *mod, GsDiag *diag)
{
    gs_u16 i;

    if (ir_count > GS_MAX_BC)
    {
        gs_diag_set(diag, 0, 0, 327, "bytecode overflow");
        return 0;
    }

    for (i = 0; i < ir_count; ++i)
        mod->bc[i] = ir[i];
    mod->bc_count = ir_count;
    return 1;
}
