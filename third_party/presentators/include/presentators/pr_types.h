#ifndef PR_TYPES_H
#define PR_TYPES_H

#include <limits.h>
#include <stddef.h>

#if UINT_MAX < 0xFFFFFFFFU
#error "presentators requires a compiler where unsigned int is at least 32 bits"
#endif

#if USHRT_MAX < 0xFFFFU
#error "presentators requires a compiler where unsigned short is at least 16 bits"
#endif

#ifdef __cplusplus
#define PR_EXTERN_C_BEGIN extern "C" {
#define PR_EXTERN_C_END   }
#else
#define PR_EXTERN_C_BEGIN
#define PR_EXTERN_C_END
#endif

typedef signed char   pr_i8;
typedef unsigned char pr_u8;
typedef signed short  pr_i16;
typedef unsigned short pr_u16;
typedef signed int    pr_i32;
typedef unsigned int  pr_u32;
typedef int           pr_bool;

#define PR_TRUE  1
#define PR_FALSE 0

#endif
