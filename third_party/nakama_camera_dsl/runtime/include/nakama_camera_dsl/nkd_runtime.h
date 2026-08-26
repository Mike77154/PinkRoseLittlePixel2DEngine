#ifndef NKD_RUNTIME_H
#define NKD_RUNTIME_H

#include "nakama_camera_dsl/nkd_vm.h"
#include "nakama_camera_dsl/nkd_program.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API void nkd_runtime_init(nkd_runtime *rt, int viewport_w, int viewport_h);
NKD_API int nkd_runtime_build(nkd_runtime *rt, const char *source);
NKD_API int nkd_runtime_start(nkd_runtime *rt);
NKD_API int nkd_runtime_tick(nkd_runtime *rt);

#ifdef __cplusplus
}
#endif

#endif
