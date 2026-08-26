#ifndef LUMI_VALUE_H
#define LUMI_VALUE_H

#include "lumi_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_value {
    lumi_u8 type;
    lumi_u8 flags;
    lumi_u16 pad0;
    union {
        lumi_bool  b;
        lumi_i32   i32;
        lumi_u32   u32;
        lumi_fixed fixed;
        lumi_slice str;
        lumi_id    id;
    } as;
} lumi_value;

lumi_value lumi_value_none(void);
lumi_value lumi_value_null(void);
lumi_value lumi_value_bool(lumi_bool b);
lumi_value lumi_value_i32(lumi_i32 v);
lumi_value lumi_value_u32(lumi_u32 v);
lumi_value lumi_value_fixed(lumi_fixed v);
lumi_value lumi_value_string(lumi_slice s);
lumi_value lumi_value_symbol(lumi_slice s);
lumi_value lumi_value_node(lumi_id id);
lumi_bool  lumi_value_truthy(lumi_value v);
int        lumi_value_from_slice(lumi_slice s, lumi_value* out);
void       lumi_value_to_cstr(lumi_value v, char* out, lumi_u16 out_cap);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_VALUE_H */
