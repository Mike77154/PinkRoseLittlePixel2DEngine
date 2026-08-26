#ifndef NKD_AST_H
#define NKD_AST_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API void nkd_ast_reset(nkd_program *p);
NKD_API int nkd_ast_new(nkd_program *p, int type, int line);
NKD_API void nkd_ast_add_child(nkd_program *p, int parent, int child);
NKD_API void nkd_dump_ast(const nkd_program *p, char *out_text, int out_cap);

#ifdef __cplusplus
}
#endif

#endif
