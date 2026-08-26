#ifndef NKD_BUILTINS_H
#define NKD_BUILTINS_H

#include "nakama_camera_dsl/nkd_vm.h"
#include "nakama_camera_dsl/nkd_bytecode.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API int nkd_builtins_apply(nkd_vm *vm, const nkd_program *p, const nkd_bc_inst *bc);

#ifdef __cplusplus
}
#endif

#endif
