#ifndef NKD_UTIL_H
#define NKD_UTIL_H

#include "nakama_camera_dsl/nkd_config.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API int nkd_util_min_int(int a, int b);
NKD_API int nkd_util_max_int(int a, int b);
NKD_API int nkd_util_clamp_int(int value, int lo, int hi);
NKD_API int nkd_util_align4(int value);
NKD_API void nkd_util_zero(void *ptr, int byte_count);

#ifdef __cplusplus
}
#endif

#endif
