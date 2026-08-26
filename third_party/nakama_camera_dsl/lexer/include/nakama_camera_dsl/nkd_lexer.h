#ifndef NKD_LEXER_H
#define NKD_LEXER_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API int nkd_lex(nkd_program *p, const char *source);

#ifdef __cplusplus
}
#endif

#endif
