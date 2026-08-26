#ifndef ATLN_PROGRAM_H
#define ATLN_PROGRAM_H

#include "atln_bytecode.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_PropAssign {
    int property_symbol;
    int value_index;
    int first_knot_value;
    int knot_count;
    int circular_mode;
    int circles_value_index;
} ATLN_PropAssign;

typedef struct ATLN_ChoiceEntry {
    int weight_value_index;
    int target_pc;
} ATLN_ChoiceEntry;

typedef struct ATLN_ChoiceSet {
    int first_entry;
    int count;
} ATLN_ChoiceSet;

typedef struct ATLN_EventHandler {
    int event_symbol;
    int entry_pc;
} ATLN_EventHandler;

typedef struct ATLN_TransformInfo {
    int name_symbol;
    int entry_pc;
    int handler_first;
    int handler_count;
    ATLN_AstUnitKind unit_kind;
} ATLN_TransformInfo;

typedef struct ATLN_Program {
    char *source_copy;
    int source_length;
    ATLN_Symtab symtab;
    ATLN_Value *values;
    int value_count;
    int value_capacity;
    ATLN_PropAssign *props;
    int prop_count;
    int prop_capacity;
    ATLN_ChoiceEntry *choice_entries;
    int choice_entry_count;
    int choice_entry_capacity;
    ATLN_ChoiceSet *choice_sets;
    int choice_set_count;
    int choice_set_capacity;
    ATLN_EventHandler *handlers;
    int handler_count;
    int handler_capacity;
    ATLN_TransformInfo *transforms;
    int transform_count;
    int transform_capacity;
    ATLN_IrProgram ir;
    ATLN_BytecodeBuffer bc;
    int join_slots_required;
    int loop_slots_required;
} ATLN_Program;

ATLN_Result atln_program_init_storage(ATLN_Program *program, ATLN_Arena *arena, int max_values, int max_props, int max_choices, int max_choice_entries, int max_handlers, int max_transforms, int max_ir, int max_code);
ATLN_Result atln_program_add_value(ATLN_Program *program, ATLN_Value value, int *out_index);
ATLN_Result atln_program_add_prop(ATLN_Program *program, ATLN_PropAssign prop, int *out_index);
ATLN_Result atln_program_add_choice_set(ATLN_Program *program, ATLN_ChoiceSet set, int *out_index);
ATLN_Result atln_program_add_choice_entry(ATLN_Program *program, ATLN_ChoiceEntry entry, int *out_index);
ATLN_Result atln_program_add_handler(ATLN_Program *program, ATLN_EventHandler handler, int *out_index);
ATLN_Result atln_program_add_transform(ATLN_Program *program, ATLN_TransformInfo transform, int *out_index);
const ATLN_TransformInfo *atln_program_find_transform(const ATLN_Program *program, const char *name);
ATLN_Span atln_program_symbol_name(const ATLN_Program *program, int symbol_id);

#ifdef __cplusplus
}
#endif

#endif
