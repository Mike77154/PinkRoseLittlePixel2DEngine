#ifndef NKD_REGISTRY_H
#define NKD_REGISTRY_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API int nkd_registry_keyword(const char *text);
NKD_API int nkd_registry_mode_from_token(int token_type);
NKD_API int nkd_registry_mode_from_text(const char *text);

#ifdef __cplusplus
}
#endif

#endif
