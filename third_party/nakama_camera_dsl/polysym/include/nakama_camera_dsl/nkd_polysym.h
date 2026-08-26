#ifndef NKD_POLYSYM_H
#define NKD_POLYSYM_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API int nkd_polysym_kind_from_text(const char *text);
NKD_API int nkd_polysym_find_any(const nkd_program *p, const char *name);
NKD_API int nkd_polysym_declare(nkd_program *p, const char *name, int kind);

#ifdef __cplusplus
}
#endif

#endif
