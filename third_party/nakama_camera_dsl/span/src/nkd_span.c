#include "nakama_camera_dsl/nkd_span.h"

nkd_span nkd_span_make(int line, int column, int offset, int length)
{
    nkd_span span;
    span.line = line;
    span.column = column;
    span.offset = offset;
    span.length = length;
    return span;
}

nkd_span nkd_span_none(void)
{
    return nkd_span_make(0, 0, -1, 0);
}

int nkd_span_is_valid(nkd_span span)
{
    return span.offset >= 0;
}
