#ifndef NKD_TRANSPILER_H
#define NKD_TRANSPILER_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API void nkd_transpile_bytecode_as_c(const nkd_program *p, char *out_text, int out_cap);
NKD_API void nkd_transpile_script_notes(const nkd_program *p, char *out_text, int out_cap);

#ifdef __cplusplus
}
#endif

#endif
