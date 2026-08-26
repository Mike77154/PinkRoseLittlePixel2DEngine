#ifndef ATLN_REPLACE_H
#define ATLN_REPLACE_H

#include "atln_program.h"
#include "atln_arena.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_PropertySlot {
    int property_symbol;
    ATLN_Bool is_set;
    ATLN_Value value;
} ATLN_PropertySlot;

typedef struct ATLN_PropertyBank {
    ATLN_PropertySlot *slots;
    int count;
    int capacity;
} ATLN_PropertyBank;

typedef struct ATLN_TransformChain {
    int *items;
    int count;
    int capacity;
} ATLN_TransformChain;

ATLN_Result atln_property_bank_init(ATLN_PropertyBank *bank, ATLN_Arena *arena, int capacity);
void atln_property_bank_clear(ATLN_PropertyBank *bank);
int atln_property_bank_find(const ATLN_PropertyBank *bank, int property_symbol);
ATLN_Result atln_property_bank_set(ATLN_PropertyBank *bank, int property_symbol, ATLN_Value value);
ATLN_Result atln_property_bank_get(const ATLN_PropertyBank *bank, int property_symbol, ATLN_Value *out_value);
ATLN_Result atln_property_bank_inherit(ATLN_PropertyBank *dst, const ATLN_PropertyBank *src);
ATLN_Result atln_transform_chain_init(ATLN_TransformChain *chain, ATLN_Arena *arena, int capacity);
ATLN_Result atln_transform_chain_push(ATLN_TransformChain *chain, int transform_id);
int atln_replace_match_count(const ATLN_TransformChain *old_chain, const ATLN_TransformChain *new_chain);
int atln_replace_old_index(const ATLN_TransformChain *old_chain, const ATLN_TransformChain *new_chain, int new_index);

#ifdef __cplusplus
}
#endif

#endif
