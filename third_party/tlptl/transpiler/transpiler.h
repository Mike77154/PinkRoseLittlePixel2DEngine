#ifndef GK_TRANSPILER_H
#define GK_TRANSPILER_H

#include "IR.h"

int gk_transpiler_emit_c_stub(const GK_Ir *ir, char *out_text, int capacity, GK_Error *error);

#endif
