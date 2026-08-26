#ifndef NKD_COMMON_H
#define NKD_COMMON_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API int nkd_ascii_is_alpha(char c);
NKD_API int nkd_ascii_is_digit(char c);
NKD_API int nkd_ascii_is_alnum(char c);
NKD_API int nkd_text_eq(const char *a, const char *b);
NKD_API void nkd_text_clear(char *dst, int cap);
NKD_API void nkd_text_copy(char *dst, int cap, const char *src);
NKD_API void nkd_text_append(char *dst, int cap, const char *src);
NKD_API void nkd_text_append_line(char *dst, int cap, const char *src);
NKD_API void nkd_set_error(nkd_program *p, const char *msg, const char *text, int number);
NKD_API int nkd_has_error(const nkd_program *p);

#ifdef __cplusplus
}
#endif

#endif
