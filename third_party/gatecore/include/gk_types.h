#ifndef GK_TYPES_H
#define GK_TYPES_H

#include "gk_config.h"

typedef signed char        gk_i8;
typedef unsigned char      gk_u8;
typedef signed short       gk_i16;
typedef unsigned short     gk_u16;
typedef signed long        gk_i32;
typedef unsigned long      gk_u32;

typedef enum GK_Bool
{
    GK_FALSE = 0,
    GK_TRUE  = 1
} GK_Bool;

typedef enum GK_Status
{
    GK_STATUS_OK = 0,
    GK_STATUS_ERR = -1,
    GK_STATUS_FULL = -2,
    GK_STATUS_NOT_FOUND = -3,
    GK_STATUS_BAD_ARG = -4,
    GK_STATUS_DENIED = -5,
    GK_STATUS_HALTED = -6
} GK_Status;

typedef struct GK_StringRef
{
    char text[GK_MAX_TEXT];
} GK_StringRef;

#endif
