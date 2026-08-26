#include <stdio.h>
#include <string.h>
#include "nakama_camera_dsl/nakama_camera_dsl.h"

int nkd_bc_append(nkd_bc_inst *dst, int *count, int cap, const nkd_bc_inst *inst)
{
    if (dst == 0 || count == 0 || inst == 0) {
        return 0;
    }
    if (*count >= cap) {
        return 0;
    }
    dst[*count] = *inst;
    *count += 1;
    return 1;
}

static int nkd_compile_camera_slot(nkd_program *p, const char *name)
{
    int sym;
    sym = nkd_symtab_find_or_add(p, name, NKD_SYM_CAMERA);
    if (sym < 0) {
        return -1;
    }
    return p->symbols[sym].slot;
}

static int nkd_compile_var_slot(nkd_program *p, const char *name)
{
    int sym;
    sym = nkd_symtab_find_or_add(p, name, NKD_SYM_VAR);
    if (sym < 0) {
        return -1;
    }
    return p->symbols[sym].slot;
}

static void nkd_bc_take_fx(nkd_bc_inst *bc, const nkd_ir_inst *ir)
{
    bc->x = ir->fx[0];
    bc->y = ir->fx[1];
    bc->z = ir->fx[2];
    bc->w = ir->fx[3];
    bc->p = ir->fx[4];
    bc->q = ir->fx[5];
}

static int nkd_compile_array(nkd_program *p, const nkd_ir_inst *ir, int ir_count, nkd_bc_inst *bc, int *bc_count)
{
    int i;
    int slot;
    nkd_bc_inst inst;

    *bc_count = 0;
    for (i = 0; i < ir_count; ++i) {
        memset(&inst, 0, sizeof(inst));
        slot = -1;
        switch (ir[i].op) {
            case NKD_AST_CAMERA:
                slot = nkd_compile_camera_slot(p, ir[i].name);
                if (slot < 0) return 0;
                inst.op = NKD_BC_CAMERA_NEW;
                inst.a = slot;
                break;
            case NKD_AST_CAMERA_MODE:
                slot = nkd_compile_camera_slot(p, ir[i].name);
                if (slot < 0) return 0;
                inst.op = NKD_BC_CAMERA_MODE;
                inst.a = slot;
                inst.b = ir[i].iv[0];
                nkd_bc_take_fx(&inst, &ir[i]);
                break;
            case NKD_AST_USE_CAMERA:
                slot = nkd_compile_camera_slot(p, ir[i].name);
                if (slot < 0) return 0;
                inst.op = NKD_BC_USE_CAMERA;
                inst.a = slot;
                break;
            case NKD_AST_VIEWPORT:
                inst.op = NKD_BC_VIEWPORT;
                inst.a = ir[i].iv[0];
                inst.b = ir[i].iv[1];
                break;
            case NKD_AST_SET_POSITION:
                slot = nkd_compile_camera_slot(p, ir[i].name);
                if (slot < 0) return 0;
                inst.op = NKD_BC_SET_POSITION;
                inst.a = slot;
                nkd_bc_take_fx(&inst, &ir[i]);
                break;
            case NKD_AST_MOVE:
                slot = nkd_compile_camera_slot(p, ir[i].name);
                if (slot < 0) return 0;
                inst.op = NKD_BC_MOVE;
                inst.a = slot;
                nkd_bc_take_fx(&inst, &ir[i]);
                break;
            case NKD_AST_SET_TARGET:
                slot = nkd_compile_camera_slot(p, ir[i].name);
                if (slot < 0) return 0;
                inst.op = NKD_BC_SET_TARGET;
                inst.a = slot;
                nkd_bc_take_fx(&inst, &ir[i]);
                break;
            case NKD_AST_SET_ROTATION:
                slot = nkd_compile_camera_slot(p, ir[i].name);
                if (slot < 0) return 0;
                inst.op = NKD_BC_SET_ROTATION;
                inst.a = slot;
                nkd_bc_take_fx(&inst, &ir[i]);
                break;
            case NKD_AST_TURN:
                slot = nkd_compile_camera_slot(p, ir[i].name);
                if (slot < 0) return 0;
                inst.op = NKD_BC_TURN;
                inst.a = slot;
                nkd_bc_take_fx(&inst, &ir[i]);
                break;
            case NKD_AST_ZOOM:
                slot = nkd_compile_camera_slot(p, ir[i].name);
                if (slot < 0) return 0;
                inst.op = NKD_BC_ZOOM;
                inst.a = slot;
                inst.x = ir[i].fx[0];
                break;
            case NKD_AST_LET:
            case NKD_AST_SET:
                slot = nkd_compile_var_slot(p, ir[i].name);
                if (slot < 0) return 0;
                inst.op = NKD_BC_VAR_SET;
                inst.a = slot;
                inst.x = ir[i].fx[0];
                break;
            case NKD_AST_ADD:
                slot = nkd_compile_var_slot(p, ir[i].name);
                if (slot < 0) return 0;
                inst.op = NKD_BC_VAR_ADD;
                inst.a = slot;
                inst.x = ir[i].fx[0];
                break;
            case NKD_AST_PRINT:
                if (ir[i].iv[0] == 1) {
                    slot = nkd_compile_var_slot(p, ir[i].name);
                    if (slot < 0) return 0;
                    inst.op = NKD_BC_PRINT_VAR;
                    inst.a = slot;
                } else {
                    inst.op = NKD_BC_PRINT_VALUE;
                    inst.x = ir[i].fx[0];
                }
                break;
            default:
                nkd_set_error(p, "cannot compile op near index %d", 0, i);
                return 0;
        }
        if (!nkd_bc_append(bc, bc_count, NKD_MAX_BC, &inst)) {
            nkd_set_error(p, "bytecode overflow near item %d", 0, i);
            return 0;
        }
    }
    return 1;
}

int nkd_compile(nkd_program *p)
{
    if (p == 0) {
        return 0;
    }
    nkd_symtab_reset(p);
    p->error[0] = '\0';
    if (!nkd_compile_array(p, p->ir_init, p->ir_init_count, p->bc_init, &p->bc_init_count)) {
        return 0;
    }
    if (!nkd_compile_array(p, p->ir_tick, p->ir_tick_count, p->bc_tick, &p->bc_tick_count)) {
        return 0;
    }
    return 1;
}

static void nkd_dump_bc_array(const nkd_bc_inst *bc, int count, char *out_text, int out_cap, const char *title)
{
    int i;
    char line[240];
    char x[48];
    char y[48];
    char z[48];

    nkd_text_append_line(out_text, out_cap, title);
    for (i = 0; i < count; ++i) {
        nkd_fx_to_text(bc[i].x, x, (int) sizeof(x));
        nkd_fx_to_text(bc[i].y, y, (int) sizeof(y));
        nkd_fx_to_text(bc[i].z, z, (int) sizeof(z));
        sprintf(line, "%04d %-16s a=%d b=%d c=%d x=%s y=%s z=%s", i, nkd_bc_name(bc[i].op), bc[i].a, bc[i].b, bc[i].c, x, y, z);
        nkd_text_append_line(out_text, out_cap, line);
    }
}

void nkd_dump_bytecode(const nkd_program *p, char *out_text, int out_cap)
{
    if (p == 0 || out_text == 0 || out_cap <= 0) {
        return;
    }
    out_text[0] = '\0';
    nkd_dump_bc_array(p->bc_init, p->bc_init_count, out_text, out_cap, "init bytecode:");
    nkd_dump_bc_array(p->bc_tick, p->bc_tick_count, out_text, out_cap, "tick bytecode:");
}
