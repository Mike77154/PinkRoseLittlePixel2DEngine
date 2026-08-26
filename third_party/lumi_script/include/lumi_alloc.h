#ifndef LUMI_ALLOC_H
#define LUMI_ALLOC_H

#include "lumi_common.h"
#include "lumi_config.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef LUMI_ALLOC_MAX_SLOTS
#define LUMI_ALLOC_MAX_SLOTS 256u
#endif

typedef struct lumi_alloc {
    unsigned char* data;
    lumi_u16       slot_size;
    lumi_u16       cap;
    lumi_u16       used_count;
    lumi_u8        used[LUMI_ALLOC_MAX_SLOTS];
} lumi_alloc;

void  lumi_alloc_init(lumi_alloc* a, void* data, lumi_u16 slot_size, lumi_u16 cap);
void  lumi_alloc_reset(lumi_alloc* a);
void* lumi_alloc_acquire(lumi_alloc* a, lumi_u16* out_index);
int   lumi_alloc_release(lumi_alloc* a, lumi_u16 index);
void* lumi_alloc_ptr(lumi_alloc* a, lumi_u16 index);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_ALLOC_H */
