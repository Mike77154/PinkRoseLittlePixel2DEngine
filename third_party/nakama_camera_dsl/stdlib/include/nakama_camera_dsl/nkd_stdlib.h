#ifndef NKD_STDLIB_H
#define NKD_STDLIB_H

#include "nakama_camera_dsl/nkd_config.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API int nkd_stdlib_function_count(void);
NKD_API const char *nkd_stdlib_function_name(int index);
NKD_API const char *nkd_stdlib_default_scene(void);

#ifdef __cplusplus
}
#endif

#endif
