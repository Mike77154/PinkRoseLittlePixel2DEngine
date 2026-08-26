#ifndef LUV_VALUE_H
#define LUV_VALUE_H

#include "luv_types.h"

LUV_BEGIN_DECLS

typedef enum luv_val_kind {
  LUV_VAL_NONE = 0,
  LUV_VAL_INT,
  LUV_VAL_FIXED,
  LUV_VAL_BOOL,
  LUV_VAL_STR
} luv_val_kind;

typedef struct luv_value {
  luv_val_kind kind;
  union {
    luv_int i;
    luv_fixed fx;
    luv_bool b;
    luv_str s;
  } as;
} luv_value;

LUV_API luv_value luv_val_none(void);
LUV_API luv_value luv_val_int(luv_int v);
LUV_API luv_value luv_val_fixed(luv_fixed v);
LUV_API luv_value luv_val_bool(luv_bool v);
LUV_API luv_value luv_val_str(luv_str v);
LUV_API luv_bool luv_value_truthy(luv_value v);
LUV_API luv_bool luv_value_eq(luv_value a, luv_value b);
LUV_API luv_result luv_value_to_int(luv_value v, luv_int* out);
LUV_API luv_result luv_value_to_fixed(luv_value v, luv_fixed* out);

LUV_END_DECLS

#endif
