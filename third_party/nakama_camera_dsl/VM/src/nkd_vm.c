#include <string.h>
#include "nakama_camera_dsl/nakama_camera_dsl.h"
#include "nakama_camera_dsl/nkd_builtins.h"

void nkd_vm_init(nkd_vm *vm, int viewport_w, int viewport_h)
{
    if (vm == 0) {
        return;
    }
    memset(vm, 0, sizeof(*vm));
    vm->viewport_w = viewport_w;
    vm->viewport_h = viewport_h;
    vm->active_camera = -1;
}

void nkd_vm_reset(nkd_vm *vm)
{
    int viewport_w;
    int viewport_h;
    if (vm == 0) {
        return;
    }
    viewport_w = vm->viewport_w;
    viewport_h = vm->viewport_h;
    memset(vm, 0, sizeof(*vm));
    vm->viewport_w = viewport_w;
    vm->viewport_h = viewport_h;
    vm->active_camera = -1;
}

void nkd_vm_set_viewport(nkd_vm *vm, int viewport_w, int viewport_h)
{
    int i;
    if (vm == 0) {
        return;
    }
    vm->viewport_w = viewport_w;
    vm->viewport_h = viewport_h;
    for (i = 0; i < NKD_MAX_CAMERAS; ++i) {
        if (vm->cameras[i].active) {
            vm->cameras[i].viewport_w = viewport_w;
            vm->cameras[i].viewport_h = viewport_h;
        }
    }
}

static void nkd_vm_exec_array(nkd_vm *vm, const nkd_program *p, const nkd_bc_inst *bc, int count)
{
    int i;
    for (i = 0; i < count; ++i) {
        nkd_builtins_apply(vm, p, &bc[i]);
    }
}

int nkd_vm_exec_init(nkd_vm *vm, const nkd_program *p)
{
    if (vm == 0 || p == 0) {
        return 0;
    }
    nkd_vm_reset(vm);
    nkd_vm_exec_array(vm, p, p->bc_init, p->bc_init_count);
    return 1;
}

int nkd_vm_exec_tick(nkd_vm *vm, const nkd_program *p)
{
    if (vm == 0 || p == 0) {
        return 0;
    }
    nkd_vm_exec_array(vm, p, p->bc_tick, p->bc_tick_count);
    return 1;
}

int nkd_vm_camera_count(const nkd_vm *vm)
{
    int i;
    int count;
    if (vm == 0) {
        return 0;
    }
    count = 0;
    for (i = 0; i < NKD_MAX_CAMERAS; ++i) {
        if (vm->cameras[i].active) {
            count += 1;
        }
    }
    return count;
}

const nkd_camera *nkd_vm_camera(const nkd_vm *vm, int slot)
{
    if (vm == 0 || slot < 0 || slot >= NKD_MAX_CAMERAS) {
        return 0;
    }
    if (!vm->cameras[slot].active) {
        return 0;
    }
    return &vm->cameras[slot];
}

int nkd_vm_active_camera(const nkd_vm *vm)
{
    if (vm == 0) {
        return -1;
    }
    return vm->active_camera;
}

void nkd_vm_clear_logs(nkd_vm *vm)
{
    if (vm == 0) {
        return;
    }
    vm->log_count = 0;
}

int nkd_vm_log_count(const nkd_vm *vm)
{
    if (vm == 0) {
        return 0;
    }
    return vm->log_count;
}

const char *nkd_vm_log(const nkd_vm *vm, int index)
{
    if (vm == 0 || index < 0 || index >= vm->log_count) {
        return "";
    }
    return vm->logs[index];
}
