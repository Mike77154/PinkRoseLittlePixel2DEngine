#ifndef NKD_PROGRAM_H
#define NKD_PROGRAM_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API void nkd_program_init(nkd_program *p);
NKD_API const char *nkd_program_error(const nkd_program *p);
NKD_API void nkd_dump_tokens(const nkd_program *p, char *out_text, int out_cap);

#ifdef __cplusplus
}
#endif

#endif
