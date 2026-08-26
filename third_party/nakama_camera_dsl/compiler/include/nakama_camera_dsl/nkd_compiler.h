#ifndef NKD_COMPILER_H
#define NKD_COMPILER_H

#include "nakama_camera_dsl/nkd_bytecode.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    NKD_COMPILER_STAGE_EMPTY = 0,
    NKD_COMPILER_STAGE_LEXED = 1,
    NKD_COMPILER_STAGE_PARSED = 2,
    NKD_COMPILER_STAGE_SEMANTICS = 3,
    NKD_COMPILER_STAGE_IR = 4,
    NKD_COMPILER_STAGE_BYTECODE = 5
};

typedef struct nkd_compiler_s {
    nkd_program program;
    int stage;
} nkd_compiler;

NKD_API void nkd_compiler_init(nkd_compiler *c);
NKD_API int nkd_compiler_compile(nkd_compiler *c, const char *source);
NKD_API int nkd_compiler_compile_program(nkd_program *p, const char *source);
NKD_API nkd_program *nkd_compiler_program(nkd_compiler *c);
NKD_API const nkd_program *nkd_compiler_program_const(const nkd_compiler *c);
NKD_API const char *nkd_compiler_error(const nkd_compiler *c);
NKD_API int nkd_compiler_stage(const nkd_compiler *c);

#ifdef __cplusplus
}
#endif

#endif
