#include <stdio.h>
#include <string.h>
#include "nakama_camera_dsl/nkd_builtins.h"
#include "nakama_camera_dsl/nkd_common.h"
#include "nakama_camera_dsl/nkd_value.h"

static void nkd_builtins_camera_defaults(nkd_camera *cam, const char *name, int viewport_w, int viewport_h)
{
    if (cam == 0) {
        return;
    }
    memset(cam, 0, sizeof(*cam));
    cam->active = 1;
    cam->mode = NKD_MODE_PERSPECTIVE;
    cam->viewport_w = viewport_w;
    cam->viewport_h = viewport_h;
    nkd_text_copy(cam->name, NKD_MAX_IDENT + 1, name);
    cam->position = nkd_vec3_make(0, 0, nkd_fx_from_int(-10));
    cam->target = nkd_vec3_zero();
    cam->rotation = nkd_vec3_zero();
    cam->orbit_target = nkd_vec3_zero();
    cam->fov = nkd_fx_from_int(70);
    cam->near_z = nkd_fx_from_int(1);
    cam->far_z = nkd_fx_from_int(256);
    cam->ortho_size = nkd_fx_from_int(10);
    cam->zoom = nkd_fx_from_int(1);
    cam->orbit_radius = nkd_fx_from_int(10);
    cam->orbit_yaw = 0;
    cam->orbit_pitch = 0;
}

static nkd_camera *nkd_builtins_ensure_camera(nkd_vm *vm, int slot)
{
    char name[32];
    nkd_camera *cam;
    if (vm == 0 || slot < 0 || slot >= NKD_MAX_CAMERAS) {
        return 0;
    }
    cam = &vm->cameras[slot];
    if (!cam->active) {
        sprintf(name, "cam%d", slot);
        nkd_builtins_camera_defaults(cam, name, vm->viewport_w, vm->viewport_h);
    }
    if (vm->active_camera < 0) {
        vm->active_camera = slot;
    }
    return cam;
}

static void nkd_builtins_set_camera_name(nkd_vm *vm, int slot, const nkd_program *p)
{
    int i;
    if (vm == 0 || p == 0 || slot < 0 || slot >= NKD_MAX_CAMERAS) {
        return;
    }
    for (i = 0; i < p->symbol_count; ++i) {
        if (p->symbols[i].kind == NKD_SYM_CAMERA && p->symbols[i].slot == slot) {
            nkd_text_copy(vm->cameras[slot].name, NKD_MAX_IDENT + 1, p->symbols[i].name);
            return;
        }
    }
}

static void nkd_builtins_log_value(nkd_vm *vm, const char *prefix, nkd_fx value)
{
    char value_text[48];
    char line[NKD_LOG_LINE_CHARS];
    if (vm == 0 || prefix == 0) {
        return;
    }
    if (vm->log_count >= NKD_MAX_LOG_LINES) {
        return;
    }
    nkd_fx_to_text(value, value_text, (int) sizeof(value_text));
    sprintf(line, "%s%s", prefix, value_text);
    nkd_text_copy(vm->logs[vm->log_count], NKD_LOG_LINE_CHARS, line);
    vm->log_count += 1;
}

static void nkd_builtins_apply_mode(nkd_camera *cam, const nkd_bc_inst *bc)
{
    if (cam == 0 || bc == 0) {
        return;
    }
    cam->mode = bc->b;
    if (bc->b == NKD_MODE_PERSPECTIVE) {
        cam->fov = bc->x;
        cam->near_z = bc->y;
        cam->far_z = bc->z;
    } else if (bc->b == NKD_MODE_ORTHO) {
        cam->ortho_size = bc->x;
        cam->near_z = bc->y;
        cam->far_z = bc->z;
    } else if (bc->b == NKD_MODE_ORBIT) {
        cam->orbit_target = nkd_vec3_make(bc->x, bc->y, bc->z);
        cam->target = cam->orbit_target;
        cam->orbit_radius = bc->w;
        cam->orbit_yaw = bc->p;
        cam->orbit_pitch = bc->q;
    }
}

int nkd_builtins_apply(nkd_vm *vm, const nkd_program *p, const nkd_bc_inst *bc)
{
    nkd_camera *cam;

    if (vm == 0 || bc == 0) {
        return 0;
    }

    cam = 0;
    switch (bc->op) {
        case NKD_BC_CAMERA_NEW:
            cam = nkd_builtins_ensure_camera(vm, bc->a);
            if (cam != 0) {
                nkd_builtins_set_camera_name(vm, bc->a, p);
                vm->active_camera = bc->a;
            }
            break;
        case NKD_BC_CAMERA_MODE:
            cam = nkd_builtins_ensure_camera(vm, bc->a);
            if (cam != 0) {
                nkd_builtins_set_camera_name(vm, bc->a, p);
                nkd_builtins_apply_mode(cam, bc);
                vm->active_camera = bc->a;
            }
            break;
        case NKD_BC_USE_CAMERA:
            cam = nkd_builtins_ensure_camera(vm, bc->a);
            if (cam != 0) {
                nkd_builtins_set_camera_name(vm, bc->a, p);
                vm->active_camera = bc->a;
            }
            break;
        case NKD_BC_VIEWPORT:
            nkd_vm_set_viewport(vm, bc->a, bc->b);
            break;
        case NKD_BC_SET_POSITION:
            cam = nkd_builtins_ensure_camera(vm, bc->a);
            if (cam != 0) {
                cam->position = nkd_vec3_make(bc->x, bc->y, bc->z);
            }
            break;
        case NKD_BC_MOVE:
            cam = nkd_builtins_ensure_camera(vm, bc->a);
            if (cam != 0) {
                cam->position = nkd_vec3_add(cam->position, nkd_vec3_make(bc->x, bc->y, bc->z));
            }
            break;
        case NKD_BC_SET_TARGET:
            cam = nkd_builtins_ensure_camera(vm, bc->a);
            if (cam != 0) {
                cam->target = nkd_vec3_make(bc->x, bc->y, bc->z);
            }
            break;
        case NKD_BC_SET_ROTATION:
            cam = nkd_builtins_ensure_camera(vm, bc->a);
            if (cam != 0) {
                cam->rotation = nkd_vec3_make(bc->x, bc->y, bc->z);
            }
            break;
        case NKD_BC_TURN:
            cam = nkd_builtins_ensure_camera(vm, bc->a);
            if (cam != 0) {
                cam->rotation = nkd_vec3_add(cam->rotation, nkd_vec3_make(bc->x, bc->y, bc->z));
            }
            break;
        case NKD_BC_ZOOM:
            cam = nkd_builtins_ensure_camera(vm, bc->a);
            if (cam != 0) {
                cam->zoom = bc->x;
            }
            break;
        case NKD_BC_VAR_SET:
            if (bc->a >= 0 && bc->a < NKD_MAX_VARS) {
                vm->vars[bc->a] = bc->x;
            }
            break;
        case NKD_BC_VAR_ADD:
            if (bc->a >= 0 && bc->a < NKD_MAX_VARS) {
                vm->vars[bc->a] += bc->x;
            }
            break;
        case NKD_BC_PRINT_VAR:
            if (bc->a >= 0 && bc->a < NKD_MAX_VARS) {
                nkd_builtins_log_value(vm, "var=", vm->vars[bc->a]);
            }
            break;
        case NKD_BC_PRINT_VALUE:
            nkd_builtins_log_value(vm, "value=", bc->x);
            break;
        default:
            break;
    }
    return 1;
}
