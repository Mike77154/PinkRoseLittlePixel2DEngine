#ifndef GS_TYPES_H
#define GS_TYPES_H

#include <stddef.h>

typedef unsigned char  gs_u8;
typedef unsigned short gs_u16;
typedef unsigned long  gs_u32;
typedef signed long    gs_i32;
typedef float          gs_f32;
typedef int            gs_bool;

#define GS_TRUE  1
#define GS_FALSE 0

#define GS_COUNTOF(a) ((gs_u16)(sizeof(a) / sizeof((a)[0])))
#define GS_ALIGN_UP(n,a) (((n) + ((a) - 1u)) & ~((a) - 1u))
#define GS_INVALID_U16 ((gs_u16)0xFFFFu)

#endif
