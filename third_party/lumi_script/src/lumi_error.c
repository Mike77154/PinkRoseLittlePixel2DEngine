#include "lumi_error.h"

void lumi_error_init(lumi_error* err)
{
    if (err == 0) return;
    err->code = LUMI_OK;
    err->severity = 0u;
    err->phase = 0u;
    err->span = lumi_span_invalid();
    err->message = lumi_slice_from_parts(0, 0u);
}

int lumi_error_set(lumi_error* err, int code, lumi_span span, lumi_slice message)
{
    if (err == 0) return LUMI_ERR_BAD_ARG;
    err->code = code;
    err->severity = (code == LUMI_OK) ? 0u : (lumi_u8)LUMI_SEV_ERROR;
    err->phase = 0u;
    err->span = span;
    err->message = message;
    return code;
}

lumi_bool lumi_error_is_ok(const lumi_error* err)
{
    if (err == 0) return LUMI_FALSE;
    return (err->code == LUMI_OK) ? LUMI_TRUE : LUMI_FALSE;
}


void lumi_error_sink_init(lumi_error_sink* sink, lumi_error* items, lumi_u16 cap)
{
    if (sink == 0) return;
    sink->items = items;
    sink->cap = cap;
    sink->len = 0u;
    sink->dropped = 0u;
}

void lumi_error_sink_reset(lumi_error_sink* sink)
{
    if (sink == 0) return;
    sink->len = 0u;
    sink->dropped = 0u;
}

int lumi_error_push(lumi_error_sink* sink, int code, lumi_u8 severity, lumi_u8 phase, lumi_span span, lumi_slice message)
{
    lumi_u16 i;
    if (sink == 0) return LUMI_ERR_BAD_ARG;
    if (sink->items == 0 || sink->cap == 0u) return LUMI_ERR_BAD_ARG;
    if (sink->len >= sink->cap) {
        sink->dropped = (lumi_u16)(sink->dropped + 1u);
        return LUMI_ERR_OOM;
    }
    i = sink->len;
    sink->items[i].code = code;
    sink->items[i].severity = severity;
    sink->items[i].phase = phase;
    sink->items[i].span = span;
    sink->items[i].message = message;
    sink->len = (lumi_u16)(sink->len + 1u);
    return LUMI_OK;
}

const lumi_error* lumi_error_first(const lumi_error_sink* sink)
{
    if (sink == 0 || sink->items == 0 || sink->len == 0u) return 0;
    return &sink->items[0];
}

const char* lumi_error_severity_name(lumi_u8 severity)
{
    switch (severity) {
        case LUMI_SEV_NOTE: return "note";
        case LUMI_SEV_WARN: return "warn";
        case LUMI_SEV_ERROR: return "error";
        default: return "unknown";
    }
}
