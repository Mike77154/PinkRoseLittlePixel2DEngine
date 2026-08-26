#ifndef NKD_ERROR_H
#define NKD_ERROR_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API void nkd_error_clear(nkd_program *p);
NKD_API void nkd_error_set(nkd_program *p, const char *message);
NKD_API void nkd_error_set_number(nkd_program *p, const char *message, int number);
NKD_API int nkd_error_has(const nkd_program *p);
NKD_API const char *nkd_error_message(const nkd_program *p);

#ifdef __cplusplus
}
#endif

#endif
