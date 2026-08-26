#include "sldsl_internal.h"

void sldsl_span_set(SlDslSpan *span, int offset, int length, int line, int column)
{
    if (span == 0) return;
    span->offset = offset;
    span->length = length;
    span->line = line;
    span->column = column;
}

int sldsl_span_end(const SlDslSpan *span)
{
    if (span == 0) return 0;
    return span->offset + span->length;
}
