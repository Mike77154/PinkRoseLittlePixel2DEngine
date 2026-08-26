#include "span.h"

void span_init(CplSpan *span, int line, int column, int length)
{
    span->line = line;
    span->column = column;
    span->length = length;
}
