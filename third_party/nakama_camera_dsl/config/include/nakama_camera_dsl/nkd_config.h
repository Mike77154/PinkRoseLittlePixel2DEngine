#ifndef NKD_CONFIG_H
#define NKD_CONFIG_H

#ifndef NKD_API
#define NKD_API
#endif

#ifndef NKD_VERSION_MAJOR
#define NKD_VERSION_MAJOR 1
#endif
#ifndef NKD_VERSION_MINOR
#define NKD_VERSION_MINOR 2
#endif
#ifndef NKD_VERSION_PATCH
#define NKD_VERSION_PATCH 0
#endif

#ifndef NKD_FX_SCALE
#define NKD_FX_SCALE 1000L
#endif

#ifndef NKD_MAX_IDENT
#define NKD_MAX_IDENT 31
#endif
#ifndef NKD_MAX_TOKENS
#define NKD_MAX_TOKENS 2048
#endif
#ifndef NKD_MAX_AST_NODES
#define NKD_MAX_AST_NODES 1024
#endif
#ifndef NKD_MAX_IR
#define NKD_MAX_IR 2048
#endif
#ifndef NKD_MAX_BC
#define NKD_MAX_BC 4096
#endif
#ifndef NKD_MAX_SYMBOLS
#define NKD_MAX_SYMBOLS 160
#endif
#ifndef NKD_MAX_CAMERAS
#define NKD_MAX_CAMERAS 32
#endif
#ifndef NKD_MAX_VARS
#define NKD_MAX_VARS 96
#endif
#ifndef NKD_MAX_LOG_LINES
#define NKD_MAX_LOG_LINES 64
#endif
#ifndef NKD_LOG_LINE_CHARS
#define NKD_LOG_LINE_CHARS 96
#endif
#ifndef NKD_ERROR_CHARS
#define NKD_ERROR_CHARS 192
#endif
#ifndef NKD_ARENA_BYTES
#define NKD_ARENA_BYTES 8192
#endif
#ifndef NKD_DUMP_CHARS
#define NKD_DUMP_CHARS 32768
#endif
#ifndef NKD_CLI_SOURCE_CHARS
#define NKD_CLI_SOURCE_CHARS 65536
#endif

#endif
