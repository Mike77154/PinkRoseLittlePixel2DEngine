#ifndef LUMI_TYPES_H
#define LUMI_TYPES_H

#include "lumi_common.h"
#include "lumi_config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef lumi_i32 lumi_fixed;

typedef enum lumi_type_kind {
    LUMI_TYPE_NONE = 0,
    LUMI_TYPE_NULL,
    LUMI_TYPE_BOOL,
    LUMI_TYPE_I32,
    LUMI_TYPE_U32,
    LUMI_TYPE_FIXED,
    LUMI_TYPE_STRING,
    LUMI_TYPE_SYMBOL,
    LUMI_TYPE_NODE,
    LUMI_TYPE_BLOCK,
    LUMI_TYPE_ACTION
} lumi_type_kind;

const char* lumi_type_name(lumi_u8 type);
lumi_fixed  lumi_fixed_from_i32(lumi_i32 v);
lumi_i32    lumi_fixed_to_i32(lumi_fixed v);
lumi_fixed  lumi_fixed_from_parts(lumi_i32 whole, lumi_u32 frac_1000);
lumi_fixed  lumi_fixed_add(lumi_fixed a, lumi_fixed b);
lumi_fixed  lumi_fixed_sub(lumi_fixed a, lumi_fixed b);
lumi_fixed  lumi_fixed_mul(lumi_fixed a, lumi_fixed b);
lumi_fixed  lumi_fixed_div(lumi_fixed a, lumi_fixed b);
lumi_fixed  lumi_fixed_parse(lumi_slice s, int* ok);
void        lumi_fixed_to_cstr(lumi_fixed v, char* out, lumi_u16 out_cap);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_TYPES_H */
