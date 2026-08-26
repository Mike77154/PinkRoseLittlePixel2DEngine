#ifndef LUV_TRANSPILER_H
#define LUV_TRANSPILER_H

#include "luv_api.h"
#include "luv_program.h"

LUV_BEGIN_DECLS

LUV_API luv_result luv_transpile_c89(luv_program* prog, luv_writer w);
LUV_API luv_result luv_transpile_js(luv_program* prog, luv_writer w);

LUV_END_DECLS

#endif
