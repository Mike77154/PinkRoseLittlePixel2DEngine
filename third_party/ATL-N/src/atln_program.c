#include "atln/atln_program.h"

ATLN_Result atln_program_init_storage(ATLN_Program *program, ATLN_Arena *arena, int max_values, int max_props, int max_choices, int max_choice_entries, int max_handlers, int max_transforms, int max_ir, int max_code)
{
    if (program == 0 || arena == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (max_values <= 0) max_values = ATLN_DEFAULT_MAX_VALUES;
    if (max_props <= 0) max_props = ATLN_DEFAULT_MAX_PROPS;
    if (max_choices <= 0) max_choices = ATLN_DEFAULT_MAX_CHOICES;
    if (max_choice_entries <= 0) max_choice_entries = ATLN_DEFAULT_MAX_CHOICE_ENTRIES;
    if (max_handlers <= 0) max_handlers = ATLN_DEFAULT_MAX_HANDLERS;
    if (max_transforms <= 0) max_transforms = ATLN_DEFAULT_MAX_TRANSFORMS;
    if (max_ir <= 0) max_ir = ATLN_DEFAULT_MAX_IR;
    if (max_code <= 0) max_code = ATLN_DEFAULT_MAX_CODE;
    program->values = (ATLN_Value *) atln_arena_alloc_zero(arena, sizeof(ATLN_Value) * (size_t) max_values, sizeof(void *));
    program->props = (ATLN_PropAssign *) atln_arena_alloc_zero(arena, sizeof(ATLN_PropAssign) * (size_t) max_props, sizeof(void *));
    program->choice_sets = (ATLN_ChoiceSet *) atln_arena_alloc_zero(arena, sizeof(ATLN_ChoiceSet) * (size_t) max_choices, sizeof(void *));
    program->choice_entries = (ATLN_ChoiceEntry *) atln_arena_alloc_zero(arena, sizeof(ATLN_ChoiceEntry) * (size_t) max_choice_entries, sizeof(void *));
    program->handlers = (ATLN_EventHandler *) atln_arena_alloc_zero(arena, sizeof(ATLN_EventHandler) * (size_t) max_handlers, sizeof(void *));
    program->transforms = (ATLN_TransformInfo *) atln_arena_alloc_zero(arena, sizeof(ATLN_TransformInfo) * (size_t) max_transforms, sizeof(void *));
    if (program->values == 0 || program->props == 0 || program->choice_sets == 0 || program->choice_entries == 0 || program->handlers == 0 || program->transforms == 0) {
        return ATLN_ERR_OOM;
    }
    program->value_capacity = max_values;
    program->prop_capacity = max_props;
    program->choice_set_capacity = max_choices;
    program->choice_entry_capacity = max_choice_entries;
    program->handler_capacity = max_handlers;
    program->transform_capacity = max_transforms;
    program->value_count = 0;
    program->prop_count = 0;
    program->choice_set_count = 0;
    program->choice_entry_count = 0;
    program->handler_count = 0;
    program->transform_count = 0;
    program->join_slots_required = 0;
    program->loop_slots_required = 0;
    if (atln_ir_init(&program->ir, arena, max_ir) != ATLN_OK) {
        return ATLN_ERR_OOM;
    }
    if (atln_bytecode_init(&program->bc, arena, max_code) != ATLN_OK) {
        return ATLN_ERR_OOM;
    }
    return ATLN_OK;
}

ATLN_Result atln_program_add_value(ATLN_Program *program, ATLN_Value value, int *out_index)
{
    if (program == 0 || out_index == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (program->value_count >= program->value_capacity) {
        return ATLN_ERR_OVERFLOW;
    }
    program->values[program->value_count] = value;
    *out_index = program->value_count;
    program->value_count = program->value_count + 1;
    return ATLN_OK;
}

ATLN_Result atln_program_add_prop(ATLN_Program *program, ATLN_PropAssign prop, int *out_index)
{
    if (program == 0 || out_index == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (program->prop_count >= program->prop_capacity) {
        return ATLN_ERR_OVERFLOW;
    }
    program->props[program->prop_count] = prop;
    *out_index = program->prop_count;
    program->prop_count = program->prop_count + 1;
    return ATLN_OK;
}

ATLN_Result atln_program_add_choice_set(ATLN_Program *program, ATLN_ChoiceSet set, int *out_index)
{
    if (program == 0 || out_index == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (program->choice_set_count >= program->choice_set_capacity) {
        return ATLN_ERR_OVERFLOW;
    }
    program->choice_sets[program->choice_set_count] = set;
    *out_index = program->choice_set_count;
    program->choice_set_count = program->choice_set_count + 1;
    return ATLN_OK;
}

ATLN_Result atln_program_add_choice_entry(ATLN_Program *program, ATLN_ChoiceEntry entry, int *out_index)
{
    if (program == 0 || out_index == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (program->choice_entry_count >= program->choice_entry_capacity) {
        return ATLN_ERR_OVERFLOW;
    }
    program->choice_entries[program->choice_entry_count] = entry;
    *out_index = program->choice_entry_count;
    program->choice_entry_count = program->choice_entry_count + 1;
    return ATLN_OK;
}

ATLN_Result atln_program_add_handler(ATLN_Program *program, ATLN_EventHandler handler, int *out_index)
{
    if (program == 0 || out_index == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (program->handler_count >= program->handler_capacity) {
        return ATLN_ERR_OVERFLOW;
    }
    program->handlers[program->handler_count] = handler;
    *out_index = program->handler_count;
    program->handler_count = program->handler_count + 1;
    return ATLN_OK;
}

ATLN_Result atln_program_add_transform(ATLN_Program *program, ATLN_TransformInfo transform, int *out_index)
{
    if (program == 0 || out_index == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (program->transform_count >= program->transform_capacity) {
        return ATLN_ERR_OVERFLOW;
    }
    program->transforms[program->transform_count] = transform;
    *out_index = program->transform_count;
    program->transform_count = program->transform_count + 1;
    return ATLN_OK;
}

const ATLN_TransformInfo *atln_program_find_transform(const ATLN_Program *program, const char *name)
{
    ATLN_Span query;
    int i;
    if (program == 0 || name == 0) {
        return 0;
    }
    query.ptr = name;
    query.len = atln_cstr_len(name);
    i = 0;
    while (i < program->transform_count) {
        if (atln_span_eq(atln_symtab_name(&program->symtab, program->transforms[i].name_symbol), query)) {
            return &program->transforms[i];
        }
        i = i + 1;
    }
    return 0;
}

ATLN_Span atln_program_symbol_name(const ATLN_Program *program, int symbol_id)
{
    ATLN_Span empty;
    empty.ptr = 0;
    empty.len = 0;
    if (program == 0) {
        return empty;
    }
    return atln_symtab_name(&program->symtab, symbol_id);
}
