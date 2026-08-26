#include "nakama_camera_dsl/nakama_camera_dsl.h"

void nkd_config_defaults(nkd_config_snapshot *out_config)
{
    if (out_config == 0) {
        return;
    }
    out_config->max_tokens = NKD_MAX_TOKENS;
    out_config->max_ast_nodes = NKD_MAX_AST_NODES;
    out_config->max_ir = NKD_MAX_IR;
    out_config->max_bc = NKD_MAX_BC;
    out_config->max_symbols = NKD_MAX_SYMBOLS;
    out_config->max_cameras = NKD_MAX_CAMERAS;
    out_config->max_vars = NKD_MAX_VARS;
    out_config->fx_scale = (int) NKD_FX_SCALE;
    out_config->arena_bytes = NKD_ARENA_BYTES;
}
