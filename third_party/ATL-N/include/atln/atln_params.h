#ifndef ATLN_PARAMS_H
#define ATLN_PARAMS_H

#include "atln_value.h"
#include "atln_arena.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ATLN_ParamKind {
    ATLN_PARAM_POS_OR_KEY = 0,
    ATLN_PARAM_POS_ONLY,
    ATLN_PARAM_KEY_ONLY,
    ATLN_PARAM_ARGS,
    ATLN_PARAM_KWARGS
} ATLN_ParamKind;

typedef struct ATLN_Param {
    ATLN_Span name;
    ATLN_ParamKind kind;
    ATLN_Bool has_initial;
    ATLN_Value initial;
} ATLN_Param;

typedef struct ATLN_ParamSig {
    ATLN_Param *items;
    int count;
    int capacity;
    int required_count;
    int child_index;
    int old_index;
    int new_index;
} ATLN_ParamSig;

typedef struct ATLN_ParamBinding {
    ATLN_Bool is_set;
    ATLN_Value value;
} ATLN_ParamBinding;

typedef struct ATLN_Curry {
    const ATLN_ParamSig *sig;
    ATLN_ParamBinding *bindings;
    int binding_count;
} ATLN_Curry;

ATLN_Result atln_param_sig_init(ATLN_ParamSig *sig, ATLN_Arena *arena, int capacity);
ATLN_Result atln_param_sig_add(ATLN_ParamSig *sig, ATLN_Span name, ATLN_ParamKind kind, ATLN_Bool has_initial, ATLN_Value initial);
ATLN_Result atln_param_sig_parse(ATLN_ParamSig *sig, ATLN_Span text);
int atln_param_sig_find(const ATLN_ParamSig *sig, ATLN_Span name);
ATLN_Bool atln_param_sig_is_complete(const ATLN_ParamSig *sig, const ATLN_Curry *curry);
ATLN_Result atln_curry_init(ATLN_Curry *curry, ATLN_Arena *arena, const ATLN_ParamSig *sig);
ATLN_Result atln_curry_bind_pos(ATLN_Curry *curry, ATLN_Value value, int *io_pos);
ATLN_Result atln_curry_bind_key(ATLN_Curry *curry, ATLN_Span name, ATLN_Value value);
ATLN_Result atln_curry_get(const ATLN_Curry *curry, int index, ATLN_Value *out_value);

#ifdef __cplusplus
}
#endif

#endif
