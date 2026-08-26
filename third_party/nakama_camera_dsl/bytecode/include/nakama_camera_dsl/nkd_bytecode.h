#ifndef NKD_BYTECODE_H
#define NKD_BYTECODE_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API int nkd_bc_append(nkd_bc_inst *dst, int *count, int cap, const nkd_bc_inst *inst);
NKD_API int nkd_compile(nkd_program *p);
NKD_API void nkd_dump_bytecode(const nkd_program *p, char *out_text, int out_cap);

#ifdef __cplusplus
}
#endif

#endif
