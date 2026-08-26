#include "span.h"

GK_Span gk_span_make(int start, int end, int line, int column)
{
    GK_Span s;
    s.start = start;
    s.end = end;
    s.line = line;
    s.column = column;
    return s;
}
