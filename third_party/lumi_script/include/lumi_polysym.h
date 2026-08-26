#ifndef LUMI_POLYSYM_H
#define LUMI_POLYSYM_H

#include "lumi_value.h"
#include "lumi_config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_poly_entry {
    lumi_slice name;
    lumi_u16   min_args;
    lumi_u16   max_args;
    lumi_u32   type_mask;
    lumi_u16   payload;
} lumi_poly_entry;

typedef struct lumi_polysym {
    lumi_poly_entry* items;
    lumi_u16         cap;
    lumi_u16         len;
} lumi_polysym;

void lumi_polysym_init(lumi_polysym* ps, lumi_poly_entry* items, lumi_u16 cap);
void lumi_polysym_reset(lumi_polysym* ps);
int  lumi_polysym_add(lumi_polysym* ps, lumi_slice name, lumi_u16 min_args, lumi_u16 max_args, lumi_u32 type_mask, lumi_u16 payload);
int  lumi_polysym_resolve(const lumi_polysym* ps, lumi_slice name, lumi_u16 argc, lumi_u32 type_mask, lumi_u16* out_payload);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_POLYSYM_H */
