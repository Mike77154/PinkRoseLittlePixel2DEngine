#ifndef LUMI_STREAM_H
#define LUMI_STREAM_H

#include "lumi_span.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lumi_stream {
    const char* src;
    lumi_u32    len;
    lumi_u32    pos;
    lumi_u32    line;
    lumi_u32    col;
} lumi_stream;

void lumi_stream_init(lumi_stream* st, const char* src, lumi_u32 len);
lumi_bool lumi_stream_eof(const lumi_stream* st);
char lumi_stream_peek(const lumi_stream* st, lumi_u32 off);
char lumi_stream_next(lumi_stream* st);
lumi_bool lumi_stream_match(lumi_stream* st, char c);
lumi_span lumi_stream_span_here(const lumi_stream* st);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_STREAM_H */
