#include "nakama_camera_dsl/nakama_camera_dsl.h"

const char *nkd_token_name(int type)
{
    switch (type) {
        case NKD_T_EOF: return "EOF";
        case NKD_T_NEWLINE: return "NEWLINE";
        case NKD_T_IDENT: return "IDENT";
        case NKD_T_NUMBER: return "NUMBER";
        case NKD_T_LBRACE: return "LBRACE";
        case NKD_T_RBRACE: return "RBRACE";
        case NKD_T_COLON: return "COLON";
        case NKD_T_SLASH: return "SLASH";
        case NKD_T_KW_SCENE: return "SCENE";
        case NKD_T_KW_TICK: return "TICK";
        case NKD_T_KW_END: return "END";
        case NKD_T_KW_REPEAT: return "REPEAT";
        case NKD_T_KW_CAMERA: return "CAMERA";
        case NKD_T_KW_USE: return "USE";
        case NKD_T_KW_VIEWPORT: return "VIEWPORT";
        case NKD_T_KW_PERSPECTIVE: return "PERSPECTIVE";
        case NKD_T_KW_ORTHO: return "ORTHO";
        case NKD_T_KW_ORBIT: return "ORBIT";
        case NKD_T_KW_POS: return "POS";
        case NKD_T_KW_POSITION: return "POSITION";
        case NKD_T_KW_MOVE: return "MOVE";
        case NKD_T_KW_TARGET: return "TARGET";
        case NKD_T_KW_LOOKAT: return "LOOKAT";
        case NKD_T_KW_ROT: return "ROT";
        case NKD_T_KW_ROTATION: return "ROTATION";
        case NKD_T_KW_TURN: return "TURN";
        case NKD_T_KW_YAW: return "YAW";
        case NKD_T_KW_PITCH: return "PITCH";
        case NKD_T_KW_ROLL: return "ROLL";
        case NKD_T_KW_ZOOM: return "ZOOM";
        case NKD_T_KW_LET: return "LET";
        case NKD_T_KW_SET: return "SET";
        case NKD_T_KW_ADD: return "ADD";
        case NKD_T_KW_PRINT: return "PRINT";
    }
    return "TOKEN?";
}

const char *nkd_ast_name(int type)
{
    switch (type) {
        case NKD_AST_BLOCK: return "BLOCK";
        case NKD_AST_REPEAT: return "REPEAT";
        case NKD_AST_CAMERA: return "CAMERA";
        case NKD_AST_CAMERA_MODE: return "CAMERA_MODE";
        case NKD_AST_USE_CAMERA: return "USE_CAMERA";
        case NKD_AST_VIEWPORT: return "VIEWPORT";
        case NKD_AST_SET_POSITION: return "SET_POSITION";
        case NKD_AST_MOVE: return "MOVE";
        case NKD_AST_SET_TARGET: return "SET_TARGET";
        case NKD_AST_SET_ROTATION: return "SET_ROTATION";
        case NKD_AST_TURN: return "TURN";
        case NKD_AST_ZOOM: return "ZOOM";
        case NKD_AST_LET: return "LET";
        case NKD_AST_SET: return "SET";
        case NKD_AST_ADD: return "ADD";
        case NKD_AST_PRINT: return "PRINT";
    }
    return "AST?";
}

const char *nkd_bc_name(int op)
{
    switch (op) {
        case NKD_BC_NOP: return "NOP";
        case NKD_BC_CAMERA_NEW: return "CAMERA_NEW";
        case NKD_BC_CAMERA_MODE: return "CAMERA_MODE";
        case NKD_BC_USE_CAMERA: return "USE_CAMERA";
        case NKD_BC_VIEWPORT: return "VIEWPORT";
        case NKD_BC_SET_POSITION: return "SET_POSITION";
        case NKD_BC_MOVE: return "MOVE";
        case NKD_BC_SET_TARGET: return "SET_TARGET";
        case NKD_BC_SET_ROTATION: return "SET_ROTATION";
        case NKD_BC_TURN: return "TURN";
        case NKD_BC_ZOOM: return "ZOOM";
        case NKD_BC_VAR_SET: return "VAR_SET";
        case NKD_BC_VAR_ADD: return "VAR_ADD";
        case NKD_BC_PRINT_VAR: return "PRINT_VAR";
        case NKD_BC_PRINT_VALUE: return "PRINT_VALUE";
    }
    return "BC?";
}

const char *nkd_mode_name(int mode)
{
    switch (mode) {
        case NKD_MODE_PERSPECTIVE: return "perspective";
        case NKD_MODE_ORTHO: return "ortho";
        case NKD_MODE_ORBIT: return "orbit";
    }
    return "none";
}
