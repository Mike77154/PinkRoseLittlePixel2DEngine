#include "lumi_alloc.h"

void lumi_alloc_init(lumi_alloc* a, void* data, lumi_u16 slot_size, lumi_u16 cap)
{
    a->data = (unsigned char*)data;
    a->slot_size = slot_size;
    if (cap > (lumi_u16)LUMI_ALLOC_MAX_SLOTS) cap = (lumi_u16)LUMI_ALLOC_MAX_SLOTS;
    a->cap = cap;
    lumi_alloc_reset(a);
}

void lumi_alloc_reset(lumi_alloc* a)
{
    lumi_u16 i;
    a->used_count = 0u;
    for (i = 0u; i < (lumi_u16)LUMI_ALLOC_MAX_SLOTS; i = (lumi_u16)(i + 1u)) {
        a->used[i] = 0u;
    }
}

void* lumi_alloc_acquire(lumi_alloc* a, lumi_u16* out_index)
{
    lumi_u16 i;
    if (a == 0 || a->data == 0) return 0;
    for (i = 0u; i < a->cap; i = (lumi_u16)(i + 1u)) {
        if (a->used[i] == 0u) {
            a->used[i] = 1u;
            a->used_count = (lumi_u16)(a->used_count + 1u);
            if (out_index != 0) *out_index = i;
            return (void*)(a->data + ((lumi_u32)i * (lumi_u32)a->slot_size));
        }
    }
    return 0;
}

int lumi_alloc_release(lumi_alloc* a, lumi_u16 index)
{
    if (a == 0) return LUMI_ERR_BAD_ARG;
    if (index >= a->cap) return LUMI_ERR_RANGE;
    if (a->used[index] == 0u) return LUMI_ERR_NOT_FOUND;
    a->used[index] = 0u;
    if (a->used_count > 0u) a->used_count = (lumi_u16)(a->used_count - 1u);
    return LUMI_OK;
}

void* lumi_alloc_ptr(lumi_alloc* a, lumi_u16 index)
{
    if (a == 0 || a->data == 0) return 0;
    if (index >= a->cap) return 0;
    if (a->used[index] == 0u) return 0;
    return (void*)(a->data + ((lumi_u32)index * (lumi_u32)a->slot_size));
}
