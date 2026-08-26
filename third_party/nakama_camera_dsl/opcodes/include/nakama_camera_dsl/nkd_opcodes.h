#ifndef NKD_OPCODES_H
#define NKD_OPCODES_H

#include "nakama_camera_dsl/nkd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

NKD_API const char *nkd_opcode_name(int op);
NKD_API int nkd_opcode_is_camera(int op);
NKD_API int nkd_opcode_is_variable(int op);

#ifdef __cplusplus
}
#endif

#endif
