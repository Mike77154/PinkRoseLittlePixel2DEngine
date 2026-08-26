#ifndef NKD_API_H
#define NKD_API_H

#include "nakama_camera_dsl/nkd_warper.h"
#include "nakama_camera_dsl/nkd_transpiler.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API int nkd_api_build(nkd_program *p, const char *source);
NKD_API int nkd_api_run_once(nkd_runtime *rt, const char *source, int viewport_w, int viewport_h);
NKD_API const char *nkd_api_version(void);

#ifdef __cplusplus
}
#endif

#endif
