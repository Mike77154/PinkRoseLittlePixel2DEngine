#ifndef NKD_TOKEN_H
#define NKD_TOKEN_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API void nkd_token_clear(nkd_token *t);
NKD_API int nkd_token_is_block_end(const nkd_token *t);
NKD_API int nkd_token_is_statement_break(const nkd_token *t);

#ifdef __cplusplus
}
#endif

#endif
