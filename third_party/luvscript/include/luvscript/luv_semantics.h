#ifndef LUV_SEMANTICS_H
#define LUV_SEMANTICS_H

#include "luv_program.h"
#include "luv_symtab.h"
#include "luv_error.h"

LUV_BEGIN_DECLS

LUV_API luv_result luv_semantics_check_block(luv_stmt* first, luv_symtab* symbols, luv_diag* diag);
LUV_API luv_result luv_semantics_check_program(luv_program* prog, luv_symtab* symbols, luv_diag* diag);

LUV_END_DECLS

#endif
