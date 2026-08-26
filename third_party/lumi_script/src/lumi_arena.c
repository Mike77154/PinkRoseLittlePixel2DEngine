#include "lumi_arena.h"

void lumi_arena_init(lumi_arena* a, void* data, lumi_u32 cap)
{
    a->data = (unsigned char*)data;
    a->cap = cap;
    a->used = 0u;
    a->high_water = 0u;
}

void lumi_arena_reset(lumi_arena* a)
{
    a->used = 0u;
}

static lumi_u32 align_up(lumi_u32 v, lumi_u32 align)
{
    lumi_u32 rem;
    if (align == 0u) return v;
    rem = v % align;
    if (rem == 0u) return v;
    return (lumi_u32)(v + (align - rem));
}

void* lumi_arena_push(lumi_arena* a, lumi_u32 size, lumi_u32 align)
{
    lumi_u32 off;
    lumi_u32 end;
    if (a == 0 || a->data == 0) return 0;
    off = align_up(a->used, align);
    if (size > 0xFFFFFFFFUL - off) return 0;
    end = off + size;
    if (end > a->cap) return 0;
    a->used = end;
    if (a->used > a->high_water) a->high_water = a->used;
    return (void*)(a->data + off);
}

lumi_u32 lumi_arena_mark(const lumi_arena* a)
{
    if (a == 0) return 0u;
    return a->used;
}

void lumi_arena_rewind(lumi_arena* a, lumi_u32 mark)
{
    if (a == 0) return;
    if (mark <= a->used) a->used = mark;
}
