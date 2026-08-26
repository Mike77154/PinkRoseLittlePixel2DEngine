#include "atln/atln_expr.h"

void atln_expr_context_init(ATLN_ExprContext *ctx, const ATLN_Program *program, const ATLN_ExprHost *host)
{
    if (ctx == 0) {
        return;
    }
    ctx->program = program;
    ctx->host = host;
    ctx->shown_time = 0;
    ctx->anim_time = 0;
}

void atln_expr_context_set_time(ATLN_ExprContext *ctx, ATLN_Fixed shown_time, ATLN_Fixed anim_time)
{
    if (ctx == 0) {
        return;
    }
    ctx->shown_time = shown_time;
    ctx->anim_time = anim_time;
}

ATLN_Bool atln_expr_value_is_host_expr(ATLN_Value value)
{
    if (value.kind == ATLN_VALUE_EXPR || value.kind == ATLN_VALUE_SYMBOL || value.kind == ATLN_VALUE_RAW) {
        return ATLN_TRUE;
    }
    return ATLN_FALSE;
}

ATLN_Span atln_expr_span_from_value(ATLN_Value value)
{
    return value.text;
}

ATLN_Result atln_expr_eval_value(const ATLN_ExprContext *ctx, ATLN_Value value, ATLN_Value *out_value)
{
    ATLN_Result r;
    ATLN_Value resolved;
    if (out_value == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    if (value.kind == ATLN_VALUE_FIXED || value.kind == ATLN_VALUE_INT || value.kind == ATLN_VALUE_BOOL || value.kind == ATLN_VALUE_STRING || value.kind == ATLN_VALUE_NONE) {
        *out_value = value;
        return ATLN_OK;
    }
    if (value.kind == ATLN_VALUE_SYMBOL) {
        if (ctx != 0 && ctx->host != 0 && ctx->host->resolve != 0) {
            r = ctx->host->resolve(ctx->host->user, value.text, &resolved);
            if (r != ATLN_OK) {
                return r;
            }
            *out_value = resolved;
            return ATLN_OK;
        }
        *out_value = value;
        return ATLN_OK;
    }
    if (ctx != 0 && ctx->host != 0 && ctx->host->eval != 0) {
        return ctx->host->eval(ctx->host->user, value.text, ctx->shown_time, ctx->anim_time, out_value);
    }
    *out_value = value;
    return ATLN_OK;
}

ATLN_Result atln_expr_eval_number(const ATLN_ExprContext *ctx, ATLN_Value value, ATLN_Fixed *out_value)
{
    ATLN_Value v;
    ATLN_Result r;
    if (out_value == 0) {
        return ATLN_ERR_BAD_ARGUMENT;
    }
    r = atln_expr_eval_value(ctx, value, &v);
    if (r != ATLN_OK) {
        return r;
    }
    if (v.kind == ATLN_VALUE_FIXED || v.kind == ATLN_VALUE_INT || v.kind == ATLN_VALUE_BOOL) {
        *out_value = v.fixed_value;
        return ATLN_OK;
    }
    return ATLN_ERR_UNSUPPORTED;
}
