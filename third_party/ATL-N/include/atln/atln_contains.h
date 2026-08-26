#ifndef ATLN_CONTAINS_H
#define ATLN_CONTAINS_H

#include "atln_program.h"
#include "atln_arena.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_ContainsItem {
    int child_value_index;
    int entry_pc;
    ATLN_Bool has_child_value;
} ATLN_ContainsItem;

typedef struct ATLN_ContainsGroup {
    ATLN_ContainsItem *items;
    int count;
    int capacity;
} ATLN_ContainsGroup;

ATLN_Result atln_contains_group_init(ATLN_ContainsGroup *group, ATLN_Arena *arena, int capacity);
void atln_contains_group_clear(ATLN_ContainsGroup *group);
ATLN_Result atln_contains_group_add_child(ATLN_ContainsGroup *group, int child_value_index, int entry_pc);
ATLN_Result atln_contains_group_add_block(ATLN_ContainsGroup *group, int entry_pc);
ATLN_Result atln_contains_group_predict(const ATLN_ContainsGroup *group, const ATLN_Program *program, ATLN_Result (*cb)(void *user, ATLN_Value value, int entry_pc), void *user);

#ifdef __cplusplus
}
#endif

#endif
