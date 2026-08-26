#ifndef VNGN_COMMON_H
#define VNGN_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stddef.h>

#define VNGN_MAX_SOURCE_BYTES      131072L
#define VNGN_MAX_TOKENS            16384
#define VNGN_MAX_AST_NODES         8192
#define VNGN_MAX_PROGRAM_INSNS     8192
#define VNGN_MAX_SYMBOLS           4096
#define VNGN_MAX_BINDINGS          2048
#define VNGN_MAX_NATIVE_BINDINGS   256
#define VNGN_MAX_LABELS            1024
#define VNGN_MAX_VARS              1024
#define VNGN_ARENA_BYTES           262144L

#define VNGN_OK     0
#define VNGN_ERR   -1

#define VNGN_UNUSED(x) ((void)(x))

#endif
