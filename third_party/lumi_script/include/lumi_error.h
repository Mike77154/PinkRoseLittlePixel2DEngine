#ifndef LUMI_ERROR_H
#define LUMI_ERROR_H

#include "lumi_span.h"
#include "lumi_config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum lumi_error_severity {
    LUMI_SEV_NOTE = 1,
    LUMI_SEV_WARN = 2,
    LUMI_SEV_ERROR = 3
} lumi_error_severity;

typedef struct lumi_error {
    int       code;
    lumi_u8   severity;
    lumi_u8   phase;
    lumi_u16  pad0;
    lumi_span span;
    lumi_slice message;
} lumi_error;

typedef struct lumi_error_sink {
    lumi_error* items;
    lumi_u16    cap;
    lumi_u16    len;
    lumi_u16    dropped;
} lumi_error_sink;

void lumi_error_init(lumi_error* err);
int  lumi_error_set(lumi_error* err, int code, lumi_span span, lumi_slice message);
lumi_bool lumi_error_is_ok(const lumi_error* err);
void lumi_error_sink_init(lumi_error_sink* sink, lumi_error* items, lumi_u16 cap);
void lumi_error_sink_reset(lumi_error_sink* sink);
int  lumi_error_push(lumi_error_sink* sink, int code, lumi_u8 severity, lumi_u8 phase, lumi_span span, lumi_slice message);
const lumi_error* lumi_error_first(const lumi_error_sink* sink);
const char* lumi_error_severity_name(lumi_u8 severity);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_ERROR_H */
