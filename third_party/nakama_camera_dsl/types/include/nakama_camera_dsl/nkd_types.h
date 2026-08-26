#ifndef NKD_TYPES_H
#define NKD_TYPES_H

#include "nakama_camera_dsl/nkd_config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef long nkd_fx;

typedef struct nkd_vec3_s {
    nkd_fx x;
    nkd_fx y;
    nkd_fx z;
} nkd_vec3;

typedef struct nkd_token_s {
    int type;
    int line;
    nkd_fx value;
    char text[NKD_MAX_IDENT + 1];
} nkd_token;

typedef struct nkd_ast_node_s {
    int type;
    int line;
    int first_child;
    int next_sibling;
    int iv[8];
    nkd_fx fx[8];
    char name[NKD_MAX_IDENT + 1];
    char text[NKD_MAX_IDENT + 1];
} nkd_ast_node;

typedef struct nkd_ir_inst_s {
    int op;
    int iv[8];
    nkd_fx fx[8];
    char name[NKD_MAX_IDENT + 1];
    char text[NKD_MAX_IDENT + 1];
} nkd_ir_inst;

typedef struct nkd_bc_inst_s {
    int op;
    int a;
    int b;
    int c;
    int d;
    int e;
    int f;
    nkd_fx x;
    nkd_fx y;
    nkd_fx z;
    nkd_fx w;
    nkd_fx p;
    nkd_fx q;
} nkd_bc_inst;

typedef struct nkd_symbol_s {
    int kind;
    int slot;
    char name[NKD_MAX_IDENT + 1];
} nkd_symbol;

typedef struct nkd_camera_s {
    int active;
    int mode;
    char name[NKD_MAX_IDENT + 1];
    int viewport_w;
    int viewport_h;
    nkd_vec3 position;
    nkd_vec3 target;
    nkd_vec3 rotation;
    nkd_vec3 orbit_target;
    nkd_fx fov;
    nkd_fx near_z;
    nkd_fx far_z;
    nkd_fx ortho_size;
    nkd_fx zoom;
    nkd_fx orbit_radius;
    nkd_fx orbit_yaw;
    nkd_fx orbit_pitch;
} nkd_camera;

typedef struct nkd_arena_s {
    unsigned char bytes[NKD_ARENA_BYTES];
    int used;
    int high_water;
} nkd_arena;

typedef struct nkd_program_s {
    nkd_token tokens[NKD_MAX_TOKENS];
    int token_count;
    nkd_ast_node ast[NKD_MAX_AST_NODES];
    int ast_count;
    int root_scene;
    int root_tick;
    nkd_ir_inst ir_init[NKD_MAX_IR];
    int ir_init_count;
    nkd_ir_inst ir_tick[NKD_MAX_IR];
    int ir_tick_count;
    nkd_bc_inst bc_init[NKD_MAX_BC];
    int bc_init_count;
    nkd_bc_inst bc_tick[NKD_MAX_BC];
    int bc_tick_count;
    nkd_symbol symbols[NKD_MAX_SYMBOLS];
    int symbol_count;
    nkd_arena arena;
    char error[NKD_ERROR_CHARS];
} nkd_program;

typedef struct nkd_vm_s {
    nkd_camera cameras[NKD_MAX_CAMERAS];
    nkd_fx vars[NKD_MAX_VARS];
    int viewport_w;
    int viewport_h;
    int active_camera;
    int log_count;
    char logs[NKD_MAX_LOG_LINES][NKD_LOG_LINE_CHARS];
} nkd_vm;

typedef struct nkd_runtime_s {
    nkd_program program;
    nkd_vm vm;
} nkd_runtime;

typedef struct nkd_config_snapshot_s {
    int max_tokens;
    int max_ast_nodes;
    int max_ir;
    int max_bc;
    int max_symbols;
    int max_cameras;
    int max_vars;
    int fx_scale;
    int arena_bytes;
} nkd_config_snapshot;

enum {
    NKD_T_EOF = 0,
    NKD_T_NEWLINE,
    NKD_T_IDENT,
    NKD_T_NUMBER,
    NKD_T_LBRACE,
    NKD_T_RBRACE,
    NKD_T_COLON,
    NKD_T_SLASH,
    NKD_T_KW_SCENE,
    NKD_T_KW_TICK,
    NKD_T_KW_END,
    NKD_T_KW_REPEAT,
    NKD_T_KW_CAMERA,
    NKD_T_KW_USE,
    NKD_T_KW_VIEWPORT,
    NKD_T_KW_PERSPECTIVE,
    NKD_T_KW_ORTHO,
    NKD_T_KW_ORBIT,
    NKD_T_KW_POS,
    NKD_T_KW_POSITION,
    NKD_T_KW_MOVE,
    NKD_T_KW_TARGET,
    NKD_T_KW_LOOKAT,
    NKD_T_KW_ROT,
    NKD_T_KW_ROTATION,
    NKD_T_KW_TURN,
    NKD_T_KW_YAW,
    NKD_T_KW_PITCH,
    NKD_T_KW_ROLL,
    NKD_T_KW_ZOOM,
    NKD_T_KW_LET,
    NKD_T_KW_SET,
    NKD_T_KW_ADD,
    NKD_T_KW_PRINT
};

enum {
    NKD_AST_BLOCK = 1,
    NKD_AST_REPEAT,
    NKD_AST_CAMERA,
    NKD_AST_CAMERA_MODE,
    NKD_AST_USE_CAMERA,
    NKD_AST_VIEWPORT,
    NKD_AST_SET_POSITION,
    NKD_AST_MOVE,
    NKD_AST_SET_TARGET,
    NKD_AST_SET_ROTATION,
    NKD_AST_TURN,
    NKD_AST_ZOOM,
    NKD_AST_LET,
    NKD_AST_SET,
    NKD_AST_ADD,
    NKD_AST_PRINT
};

enum {
    NKD_MODE_NONE = 0,
    NKD_MODE_PERSPECTIVE = 1,
    NKD_MODE_ORTHO = 2,
    NKD_MODE_ORBIT = 3
};

enum {
    NKD_SYM_CAMERA = 1,
    NKD_SYM_VAR = 2,
    NKD_SYM_POLY = 3
};

enum {
    NKD_BC_NOP = 0,
    NKD_BC_CAMERA_NEW,
    NKD_BC_CAMERA_MODE,
    NKD_BC_USE_CAMERA,
    NKD_BC_VIEWPORT,
    NKD_BC_SET_POSITION,
    NKD_BC_MOVE,
    NKD_BC_SET_TARGET,
    NKD_BC_SET_ROTATION,
    NKD_BC_TURN,
    NKD_BC_ZOOM,
    NKD_BC_VAR_SET,
    NKD_BC_VAR_ADD,
    NKD_BC_PRINT_VAR,
    NKD_BC_PRINT_VALUE
};

NKD_API const char *nkd_token_name(int type);
NKD_API const char *nkd_ast_name(int type);
NKD_API const char *nkd_bc_name(int op);
NKD_API const char *nkd_mode_name(int mode);

#ifdef __cplusplus
}
#endif

#endif
