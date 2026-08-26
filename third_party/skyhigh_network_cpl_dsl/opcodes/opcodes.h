#ifndef CPL_OPCODES_H
#define CPL_OPCODES_H

typedef enum Opcode {
    OP_NOP = 0,
    OP_BEGIN_PROFILE = 1,
    OP_SET_TARGET = 2,
    OP_BEGIN_MODULE = 3,
    OP_SET_FIELD = 4,
    OP_END_MODULE = 5,
    OP_BEGIN_STATE = 6,
    OP_BEGIN_PATCH = 7,
    OP_END_PATCH = 8,
    OP_END_STATE = 9,
    OP_RULE = 10,
    OP_END_PROFILE = 11,
    OP_HALT = 255
} Opcode;

#endif
