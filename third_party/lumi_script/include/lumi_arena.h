#ifndef LUMI_ARENA_H
#define LUMI_ARENA_H

#include "lumi_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_arena {
    unsigned char* data;
    lumi_u32       cap;
    lumi_u32       used;
    lumi_u32       high_water;
} lumi_arena;

void  lumi_arena_init(lumi_arena* a, void* data, lumi_u32 cap);
void  lumi_arena_reset(lumi_arena* a);
void* lumi_arena_push(lumi_arena* a, lumi_u32 size, lumi_u32 align);
lumi_u32 lumi_arena_mark(const lumi_arena* a);
void  lumi_arena_rewind(lumi_arena* a, lumi_u32 mark);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_ARENA_H */
