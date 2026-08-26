#ifndef GK_BYTECODE_H
#define GK_BYTECODE_H

#include "ir.h"
#include "opcodes.h"

typedef enum GK_BcValueKind
{
    GK_BC_VALUE_NONE = 0,
    GK_BC_VALUE_STRING,
    GK_BC_VALUE_INT,
    GK_BC_VALUE_BOOL,
    GK_BC_VALUE_IDENT
} GK_BcValueKind;

typedef struct GK_BcValue
{
    GK_BcValueKind kind;
    long           int_value;
    int            string_id;
} GK_BcValue;

typedef struct GK_BcConst
{
    const char *text;
} GK_BcConst;

typedef struct GK_BcProperty
{
    int        object_index;
    int        key_id;
    GK_BcValue value;
} GK_BcProperty;

typedef struct GK_BcRuleInfo
{
    int event_index;
    int pc_start;
    int pc_end;
} GK_BcRuleInfo;

typedef struct GK_BcEvent
{
    int object_index;
    int name_id;
    int pc_start;
    int pc_end;
} GK_BcEvent;

typedef struct GK_BcObject
{
    int kind_id;
    int name_id;
    int property_start;
    int property_count;
    int event_start;
    int event_count;
} GK_BcObject;

typedef struct GK_BcInstruction
{
    int opcode;
    int symbol_id;
    int arg_base;
    int arg_count;
    int aux;
    int flags;
} GK_BcInstruction;

typedef struct GK_BytecodeProgram
{
    GK_Arena          *arena;
    GK_BcConst         consts[GK_MAX_CONSTS];
    GK_BcValue         values[GK_MAX_INSTRUCTIONS * GK_MAX_ARGS];
    GK_BcProperty      properties[GK_MAX_PROPERTIES];
    GK_BcObject        objects[GK_MAX_OBJECTS];
    GK_BcEvent         events[GK_MAX_EVENTS];
    GK_BcRuleInfo      rules[GK_MAX_RULES];
    GK_BcInstruction   instructions[GK_MAX_INSTRUCTIONS];
    int                const_count;
    int                value_count;
    int                property_count;
    int                object_count;
    int                event_count;
    int                rule_count;
    int                instruction_count;
} GK_BytecodeProgram;

void gk_bytecode_init(GK_BytecodeProgram *program, GK_Arena *arena);
int  gk_bytecode_from_ir(const GK_Ir *ir, GK_BytecodeProgram *program, GK_Error *error);
void gk_bytecode_print(const GK_BytecodeProgram *program);
int  gk_bytecode_save(const GK_BytecodeProgram *program, const char *path, GK_Error *error);
int  gk_bytecode_load(GK_BytecodeProgram *program, GK_Arena *arena, const char *path, GK_Error *error);

#endif
