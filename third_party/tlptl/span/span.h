#ifndef GK_SPAN_H
#define GK_SPAN_H

typedef struct GK_Span
{
    int start;
    int end;
    int line;
    int column;
} GK_Span;

GK_Span gk_span_make(int start, int end, int line, int column);

#endif
