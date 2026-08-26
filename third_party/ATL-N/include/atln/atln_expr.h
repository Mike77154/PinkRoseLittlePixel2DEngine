#ifndef ATLN_EXPR_H
#define ATLN_EXPR_H

#include "atln_program.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ATLN_ExprHost {
    void *user;
    ATLN_Result (*eval)(void *user, ATLN_Span expr, ATLN_Fixed shown_time, ATLN_Fixed anim_time, ATLN_Value *out_value);
    ATLN_Result (*resolve)(void *user, ATLN_Span name, ATLN_Value *out_value);
} ATLN_ExprHost;

typedef struct ATLN_ExprContext {
    const ATLN_Program *program;
    const ATLN_ExprHost *host;
    ATLN_Fixed shown_time;
    ATLN_Fixed anim_time;
} ATLN_ExprContext;

void atln_expr_context_init(ATLN_ExprContext *ctx, const ATLN_Program *program, const ATLN_ExprHost *host);
void atln_expr_context_set_time(ATLN_ExprContext *ctx, ATLN_Fixed shown_time, ATLN_Fixed anim_time);
ATLN_Bool atln_expr_value_is_host_expr(ATLN_Value value);
ATLN_Result atln_expr_eval_value(const ATLN_ExprContext *ctx, ATLN_Value value, ATLN_Value *out_value);
ATLN_Result atln_expr_eval_number(const ATLN_ExprContext *ctx, ATLN_Value value, ATLN_Fixed *out_value);
ATLN_Span atln_expr_span_from_value(ATLN_Value value);

#ifdef __cplusplus
}
#endif

#endif
