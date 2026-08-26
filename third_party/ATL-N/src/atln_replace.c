#include "atln/atln_replace.h"

ATLN_Result atln_property_bank_init(ATLN_PropertyBank *bank, ATLN_Arena *arena, int capacity)
{
    if (bank == 0 || arena == 0 || capacity < 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    bank->slots = 0;
    bank->count = 0;
    bank->capacity = capacity;
    if (capacity > 0) {
        bank->slots = (ATLN_PropertySlot *) atln_arena_alloc_zero(arena, sizeof(ATLN_PropertySlot) * (size_t) capacity, sizeof(void *));
        if (bank->slots == 0) {
            return ATLN_ERR_OOM;
        }
    }
    return ATLN_OK;
}

void atln_property_bank_clear(ATLN_PropertyBank *bank)
{
    int i;
    if (bank == 0) {
        return;
    }
    i = 0;
    while (i < bank->count) {
        bank->slots[i].property_symbol = 0;
        bank->slots[i].is_set = ATLN_FALSE;
        bank->slots[i].value = atln_value_none();
        i = i + 1;
    }
    bank->count = 0;
}

int atln_property_bank_find(const ATLN_PropertyBank *bank, int property_symbol)
{
    int i;
    if (bank == 0) {
        return -1;
    }
    i = 0;
    while (i < bank->count) {
        if (bank->slots[i].is_set && bank->slots[i].property_symbol == property_symbol) {
            return i;
        }
        i = i + 1;
    }
    return -1;
}

ATLN_Result atln_property_bank_set(ATLN_PropertyBank *bank, int property_symbol, ATLN_Value value)
{
    int index;
    ATLN_PropertySlot *slot;
    if (bank == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    index = atln_property_bank_find(bank, property_symbol);
    if (index < 0) {
        if (bank->count >= bank->capacity) {
            return ATLN_ERR_OVERFLOW;
        }
        index = bank->count;
        bank->count = bank->count + 1;
    }
    slot = &bank->slots[index];
    slot->property_symbol = property_symbol;
    slot->is_set = ATLN_TRUE;
    slot->value = value;
    return ATLN_OK;
}

ATLN_Result atln_property_bank_get(const ATLN_PropertyBank *bank, int property_symbol, ATLN_Value *out_value)
{
    int index;
    if (out_value == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    index = atln_property_bank_find(bank, property_symbol);
    if (index < 0) {
        return ATLN_ERR_NOT_FOUND;
    }
    *out_value = bank->slots[index].value;
    return ATLN_OK;
}

ATLN_Result atln_property_bank_inherit(ATLN_PropertyBank *dst, const ATLN_PropertyBank *src)
{
    int i;
    ATLN_Result r;
    if (dst == 0 || src == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    i = 0;
    while (i < src->count) {
        if (src->slots[i].is_set) {
            r = atln_property_bank_set(dst, src->slots[i].property_symbol, src->slots[i].value);
            if (r != ATLN_OK) {
                return r;
            }
        }
        i = i + 1;
    }
    return ATLN_OK;
}

ATLN_Result atln_transform_chain_init(ATLN_TransformChain *chain, ATLN_Arena *arena, int capacity)
{
    if (chain == 0 || arena == 0 || capacity < 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    chain->items = 0;
    chain->count = 0;
    chain->capacity = capacity;
    if (capacity > 0) {
        chain->items = (int *) atln_arena_alloc_zero(arena, sizeof(int) * (size_t) capacity, sizeof(void *));
        if (chain->items == 0) {
            return ATLN_ERR_OOM;
        }
    }
    return ATLN_OK;
}

ATLN_Result atln_transform_chain_push(ATLN_TransformChain *chain, int transform_id)
{
    if (chain == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (chain->count >= chain->capacity) {
        return ATLN_ERR_OVERFLOW;
    }
    chain->items[chain->count] = transform_id;
    chain->count = chain->count + 1;
    return ATLN_OK;
}

int atln_replace_match_count(const ATLN_TransformChain *old_chain, const ATLN_TransformChain *new_chain)
{
    int old_i;
    int new_i;
    int n;
    if (old_chain == 0 || new_chain == 0) {
        return 0;
    }
    old_i = old_chain->count - 1;
    new_i = new_chain->count - 1;
    n = 0;
    while (old_i >= 0 && new_i >= 0) {
        n = n + 1;
        old_i = old_i - 1;
        new_i = new_i - 1;
    }
    return n;
}

int atln_replace_old_index(const ATLN_TransformChain *old_chain, const ATLN_TransformChain *new_chain, int new_index)
{
    int shift;
    if (old_chain == 0 || new_chain == 0 || new_index < 0 || new_index >= new_chain->count) {
        return -1;
    }
    shift = new_chain->count - 1 - new_index;
    if (shift < 0 || shift >= old_chain->count) {
        return -1;
    }
    return old_chain->count - 1 - shift;
}
