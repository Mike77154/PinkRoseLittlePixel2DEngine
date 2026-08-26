#ifndef GK_CONFIG_H
#define GK_CONFIG_H

#define GK_MAX_SOURCE_SIZE        65536
#define GK_MAX_TOKENS             8192
#define GK_MAX_ARGS               12
#define GK_MAX_OBJECTS            64
#define GK_MAX_PROPERTIES         256
#define GK_MAX_EVENTS             256
#define GK_MAX_RULES              512
#define GK_MAX_ACTIONS            2048
#define GK_MAX_IR_OBJECTS         GK_MAX_OBJECTS
#define GK_MAX_IR_PROPERTIES      GK_MAX_PROPERTIES
#define GK_MAX_IR_EVENTS          GK_MAX_EVENTS
#define GK_MAX_IR_RULES           GK_MAX_RULES
#define GK_MAX_IR_ACTIONS         GK_MAX_ACTIONS
#define GK_MAX_CONSTS             512
#define GK_MAX_INSTRUCTIONS       4096
#define GK_MAX_RUNTIME_BINDINGS   192
#define GK_MAX_INVENTORY          32
#define GK_MAX_FLAGS              64
#define GK_MAX_VARS               64
#define GK_MAX_PATH               260
#define GK_MAX_INCLUDE_DEPTH      8
#define GK_MAX_INCLUDE_LINE       1024
#define GK_MAX_EVENT_DEPTH        16
#define GK_ARENA_CAPACITY         131072

#define GK_TRUE  1
#define GK_FALSE 0

#endif
