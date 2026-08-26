#ifndef NKD_WARPER_H
#define NKD_WARPER_H

#include "nakama_camera_dsl/nkd_runtime.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API int nkd_warper_run_source(nkd_runtime *rt, const char *source, int viewport_w, int viewport_h);
NKD_API int nkd_warper_compile_only(nkd_program *p, const char *source);

#ifdef __cplusplus
}
#endif

#endif
