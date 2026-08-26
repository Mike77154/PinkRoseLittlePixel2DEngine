#ifndef LUV_CONFIG_H
#define LUV_CONFIG_H

#ifdef __cplusplus
#define LUV_BEGIN_DECLS extern "C" {
#define LUV_END_DECLS }
#else
#define LUV_BEGIN_DECLS
#define LUV_END_DECLS
#endif

#ifndef LUV_API
#define LUV_API extern
#endif

#ifndef LUV_INT
#define LUV_INT long
#endif

#ifndef LUV_SIZE
#define LUV_SIZE unsigned long
#endif

#ifndef LUV_U32
#define LUV_U32 unsigned long
#endif

#ifndef LUV_I32
#define LUV_I32 long
#endif

#ifndef LUV_U16
#define LUV_U16 unsigned int
#endif

#ifndef LUV_U8
#define LUV_U8 unsigned char
#endif

#ifndef LUV_TRUE
#define LUV_TRUE 1
#endif

#ifndef LUV_FALSE
#define LUV_FALSE 0
#endif

#ifndef LUV_NULL
#define LUV_NULL ((void*)0)
#endif

#ifndef LUV_DEFAULT_VAR_CAP
#define LUV_DEFAULT_VAR_CAP 128
#endif

#ifndef LUV_DEFAULT_STACK_CAP
#define LUV_DEFAULT_STACK_CAP 256
#endif

#ifndef LUV_DEFAULT_REGISTRY_CAP
#define LUV_DEFAULT_REGISTRY_CAP 96
#endif

#ifndef LUV_DEFAULT_BYTECODE_CAP
#define LUV_DEFAULT_BYTECODE_CAP 1024
#endif

#ifndef LUV_DEFAULT_FUNCTION_CAP
#define LUV_DEFAULT_FUNCTION_CAP 64
#endif

#ifndef LUV_DEFAULT_EVENT_CAP
#define LUV_DEFAULT_EVENT_CAP 64
#endif

#ifndef LUV_DEFAULT_CALL_DEPTH
#define LUV_DEFAULT_CALL_DEPTH 16
#endif

#ifndef LUV_DEFAULT_LOOP_LIMIT
#define LUV_DEFAULT_LOOP_LIMIT 100000L
#endif

#ifndef LUV_MAX_PARAMS
#define LUV_MAX_PARAMS 16
#endif

#ifndef LUV_FIXED_SHIFT
#define LUV_FIXED_SHIFT 16
#endif

#define LUV_FIXED_ONE ((luv_fixed)1L << LUV_FIXED_SHIFT)

LUV_BEGIN_DECLS
LUV_API const char* luv_config_profile(void);
LUV_END_DECLS

#endif
