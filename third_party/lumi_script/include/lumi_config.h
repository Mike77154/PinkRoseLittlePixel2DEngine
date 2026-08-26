#ifndef LUMI_CONFIG_H
#define LUMI_CONFIG_H

#include "lumi_common.h"

#ifndef LUMI_MAX_TOKENS
#define LUMI_MAX_TOKENS 4096u
#endif

#ifndef LUMI_MAX_NODES
#define LUMI_MAX_NODES 2048u
#endif

#ifndef LUMI_MAX_LIST_NODES
#define LUMI_MAX_LIST_NODES 4096u
#endif

#ifndef LUMI_MAX_SYMBOLS
#define LUMI_MAX_SYMBOLS 512u
#endif

#ifndef LUMI_MAX_POLYSYMS
#define LUMI_MAX_POLYSYMS 256u
#endif

#ifndef LUMI_MAX_BINDINGS
#define LUMI_MAX_BINDINGS 128u
#endif

#ifndef LUMI_MAX_VARS
#define LUMI_MAX_VARS 256u
#endif

#ifndef LUMI_MAX_STORE
#define LUMI_MAX_STORE LUMI_MAX_VARS
#endif

#ifndef LUMI_MAX_ERRORS
#define LUMI_MAX_ERRORS 64u
#endif

#ifndef LUMI_MAX_CMD_ARGS
#define LUMI_MAX_CMD_ARGS 24u
#endif


#ifndef LUMI_MAX_ERROR_TEXT
#define LUMI_MAX_ERROR_TEXT 128u
#endif

#ifndef LUMI_MAX_IR
#define LUMI_MAX_IR 4096u
#endif

#ifndef LUMI_MAX_BYTECODE
#define LUMI_MAX_BYTECODE 4096u
#endif

#ifndef LUMI_MAX_CONSTS
#define LUMI_MAX_CONSTS 512u
#endif

#ifndef LUMI_MAX_CALL_FRAMES
#define LUMI_MAX_CALL_FRAMES 32u
#endif

#ifndef LUMI_MAX_LOOP_FRAMES
#define LUMI_MAX_LOOP_FRAMES 32u
#endif

#ifndef LUMI_MAX_VM_STEPS
#define LUMI_MAX_VM_STEPS 100000u
#endif

#ifndef LUMI_FIXED_SHIFT
#define LUMI_FIXED_SHIFT 16u
#endif

#ifndef LUMI_FIXED_ONE
#define LUMI_FIXED_ONE 65536L
#endif

#ifndef LUMI_BUILD_NAME
#define LUMI_BUILD_NAME "lumi_script_dsl_minimum_c89"
#endif

#ifndef LUMI_BUILD_VERSION
#define LUMI_BUILD_VERSION "0.3.0"
#endif

const char* lumi_config_build_name(void);
const char* lumi_config_build_version(void);
lumi_u32 lumi_config_fixed_shift(void);
lumi_i32 lumi_config_fixed_one(void);

#endif /* LUMI_CONFIG_H */
