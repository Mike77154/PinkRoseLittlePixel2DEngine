#ifndef NKD_VM_H
#define NKD_VM_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API void nkd_vm_init(nkd_vm *vm, int viewport_w, int viewport_h);
NKD_API void nkd_vm_reset(nkd_vm *vm);
NKD_API void nkd_vm_set_viewport(nkd_vm *vm, int viewport_w, int viewport_h);
NKD_API int nkd_vm_exec_init(nkd_vm *vm, const nkd_program *p);
NKD_API int nkd_vm_exec_tick(nkd_vm *vm, const nkd_program *p);
NKD_API int nkd_vm_camera_count(const nkd_vm *vm);
NKD_API const nkd_camera *nkd_vm_camera(const nkd_vm *vm, int slot);
NKD_API int nkd_vm_active_camera(const nkd_vm *vm);
NKD_API void nkd_vm_clear_logs(nkd_vm *vm);
NKD_API int nkd_vm_log_count(const nkd_vm *vm);
NKD_API const char *nkd_vm_log(const nkd_vm *vm, int index);

#ifdef __cplusplus
}
#endif

#endif
