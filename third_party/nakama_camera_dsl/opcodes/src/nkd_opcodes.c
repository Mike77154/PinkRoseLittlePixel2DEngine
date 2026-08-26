#include "nakama_camera_dsl/nkd_opcodes.h"

const char *nkd_opcode_name(int op)
{
    return nkd_bc_name(op);
}

int nkd_opcode_is_camera(int op)
{
    switch (op) {
        case NKD_BC_CAMERA_NEW:
        case NKD_BC_CAMERA_MODE:
        case NKD_BC_USE_CAMERA:
        case NKD_BC_SET_POSITION:
        case NKD_BC_MOVE:
        case NKD_BC_SET_TARGET:
        case NKD_BC_SET_ROTATION:
        case NKD_BC_TURN:
        case NKD_BC_ZOOM:
            return 1;
        default:
            return 0;
    }
}

int nkd_opcode_is_variable(int op)
{
    switch (op) {
        case NKD_BC_VAR_SET:
        case NKD_BC_VAR_ADD:
        case NKD_BC_PRINT_VAR:
            return 1;
        default:
            return 0;
    }
}
