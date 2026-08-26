#ifndef LUMI_STORE_H
#define LUMI_STORE_H

#include "lumi_value.h"
#include "lumi_config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_store_entry {
    lumi_slice key;
    lumi_value value;
    lumi_u16   flags;
} lumi_store_entry;

typedef struct lumi_store {
    lumi_store_entry items[LUMI_MAX_STORE];
    lumi_u16         cap;
    lumi_u16         len;
} lumi_store;

void lumi_store_init(lumi_store* st);
void lumi_store_reset(lumi_store* st);
int  lumi_store_find(const lumi_store* st, lumi_slice key, lumi_u16* out_index);
int  lumi_store_set(lumi_store* st, lumi_slice key, lumi_value value);
int  lumi_store_get(const lumi_store* st, lumi_slice key, lumi_value* out_value);
lumi_bool lumi_store_has(const lumi_store* st, lumi_slice key);
int  lumi_store_remove(lumi_store* st, lumi_slice key);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_STORE_H */
