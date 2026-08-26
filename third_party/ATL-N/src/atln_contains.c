#include "atln/atln_contains.h"

ATLN_Result atln_contains_group_init(ATLN_ContainsGroup *group, ATLN_Arena *arena, int capacity)
{
    if (group == 0 || arena == 0 || capacity < 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    group->items = 0;
    group->count = 0;
    group->capacity = capacity;
    if (capacity > 0) {
        group->items = (ATLN_ContainsItem *) atln_arena_alloc_zero(arena, sizeof(ATLN_ContainsItem) * (size_t) capacity, sizeof(void *));
        if (group->items == 0) {
            return ATLN_ERR_OOM;
        }
    }
    return ATLN_OK;
}

void atln_contains_group_clear(ATLN_ContainsGroup *group)
{
    int i;
    if (group == 0) return;
    i = 0;
    while (i < group->count) {
        group->items[i].child_value_index = -1;
        group->items[i].entry_pc = -1;
        group->items[i].has_child_value = ATLN_FALSE;
        i = i + 1;
    }
    group->count = 0;
}

ATLN_Result atln_contains_group_add_child(ATLN_ContainsGroup *group, int child_value_index, int entry_pc)
{
    ATLN_ContainsItem *item;
    if (group == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (group->count >= group->capacity) {
        return ATLN_ERR_OVERFLOW;
    }
    item = &group->items[group->count];
    item->child_value_index = child_value_index;
    item->entry_pc = entry_pc;
    item->has_child_value = ATLN_TRUE;
    group->count = group->count + 1;
    return ATLN_OK;
}

ATLN_Result atln_contains_group_add_block(ATLN_ContainsGroup *group, int entry_pc)
{
    ATLN_ContainsItem *item;
    if (group == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (group->count >= group->capacity) {
        return ATLN_ERR_OVERFLOW;
    }
    item = &group->items[group->count];
    item->child_value_index = -1;
    item->entry_pc = entry_pc;
    item->has_child_value = ATLN_FALSE;
    group->count = group->count + 1;
    return ATLN_OK;
}

ATLN_Result atln_contains_group_predict(const ATLN_ContainsGroup *group, const ATLN_Program *program, ATLN_Result (*cb)(void *user, ATLN_Value value, int entry_pc), void *user)
{
    int i;
    ATLN_Value v;
    ATLN_Result r;
    if (group == 0 || program == 0 || cb == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    i = 0;
    while (i < group->count) {
        if (group->items[i].has_child_value) {
            if (group->items[i].child_value_index < 0 || group->items[i].child_value_index >= program->value_count) {
                return ATLN_ERR_RUNTIME;
            }
            v = program->values[group->items[i].child_value_index];
        } else {
            v = atln_value_none();
        }
        r = cb(user, v, group->items[i].entry_pc);
        if (r != ATLN_OK) {
            return r;
        }
        i = i + 1;
    }
    return ATLN_OK;
}
